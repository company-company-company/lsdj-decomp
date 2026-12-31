#!/usr/bin/env node
// Real CPU + Video + Controller Boot Verification Suite (scripts/verify-rom-boot.mjs)
// Executes the actual emitted machine-code bytes of all 4 interactive native console ROMs:
//   1. NES .nes (6502 + PPU + $4016 Controller 1 + 2A03 APU)
//   2. C64 .prg (6502 + VIC-II + $DC00 Joystick Port 2 + MOS 6581 SID)
//   3. SMS .sms (Z80 + VDP Mode 4 + $DC Joypad + SN76489 PSG)
//   4. Genesis .md (68000 + VDP + $A10003 Pad 1 + YM2612 + SN76489 PSG)

import assert from "node:assert/strict";
import { createNativeSong, compileNativeSong } from "../src/chips/native-tracker-hub.js";

// ============================================================================
// 1. Minimal Cycle-Accurate-Enough 6502 Core (NES .nes & C64 .prg)
// ============================================================================
class Cpu6502 {
  constructor(read, write) {
    this.read = read;
    this.write = write;
    this.a = 0; this.x = 0; this.y = 0; this.sp = 0xfd; this.pc = 0;
    this.c = 0; this.z = 0; this.i = 1; this.d = 0; this.v = 0; this.n = 0;
    this.steps = 0;
  }
  r8(addr) { return this.read(addr & 0xffff) & 0xff; }
  w8(addr, val) { this.write(addr & 0xffff, val & 0xff); }
  r16(addr) { return this.r8(addr) | (this.r8(addr + 1) << 8); }
  fetch8() { const v = this.r8(this.pc); this.pc = (this.pc + 1) & 0xffff; return v; }
  fetch16() { const lo = this.fetch8(); const hi = this.fetch8(); return lo | (hi << 8); }
  setNZ(val) { const v = val & 0xff; this.z = v === 0 ? 1 : 0; this.n = (v >> 7) & 1; return v; }
  push(val) { this.w8(0x0100 + this.sp, val & 0xff); this.sp = (this.sp - 1) & 0xff; }
  pop() { this.sp = (this.sp + 1) & 0xff; return this.r8(0x0100 + this.sp); }
  status(bFlag = 0) {
    return (this.n << 7) | (this.v << 6) | 0x20 | (bFlag << 4) | (this.d << 3) | (this.i << 2) | (this.z << 1) | this.c;
  }
  setStatus(p) {
    this.n = (p >> 7) & 1; this.v = (p >> 6) & 1; this.d = (p >> 3) & 1;
    this.i = (p >> 2) & 1; this.z = (p >> 1) & 1; this.c = p & 1;
  }
  reset() { this.pc = this.r16(0xfffc); this.sp = 0xfd; this.i = 1; }
  nmi() {
    this.push((this.pc >> 8) & 0xff);
    this.push(this.pc & 0xff);
    this.push(this.status(0));
    this.i = 1;
    this.pc = this.r16(0xfffa);
  }
  branch(cond) {
    const off = this.fetch8();
    if (cond) {
      const rel = off & 0x80 ? off - 256 : off;
      this.pc = (this.pc + rel) & 0xffff;
    }
  }
  cmp(reg, val) {
    const diff = (reg - val) & 0x1ff;
    this.c = reg >= val ? 1 : 0;
    this.setNZ(diff & 0xff);
  }
  step() {
    this.steps++;
    const op = this.fetch8();
    switch (op) {
      case 0x00: this.pc = (this.pc + 1) & 0xffff; this.push((this.pc >> 8) & 0xff); this.push(this.pc & 0xff); this.push(this.status(1)); this.i = 1; this.pc = this.r16(0xfffe); break;
      case 0x05: this.a = this.setNZ(this.a | this.r8(this.fetch8())); break; // ORA zp
      case 0x09: this.a = this.setNZ(this.a | this.fetch8()); break; // ORA #
      case 0x0a: this.c = (this.a >> 7) & 1; this.a = this.setNZ(this.a << 1); break; // ASL A
      case 0x10: this.branch(!this.n); break; // BPL
      case 0x18: this.c = 0; break; // CLC
      case 0x19: { const a = this.fetch16(); this.a = this.setNZ(this.a | this.r8((a + this.y) & 0xffff)); break; } // ORA abs,Y
      case 0x20: { const t = this.fetch16(); const ret = (this.pc - 1) & 0xffff; this.push((ret >> 8) & 0xff); this.push(ret & 0xff); this.pc = t; break; } // JSR
      case 0x25: this.a = this.setNZ(this.a & this.r8(this.fetch8())); break; // AND zp
      case 0x26: { const zp = this.fetch8(); const v = (this.r8(zp) << 1) | this.c; this.c = (v >> 8) & 1; this.w8(zp, this.setNZ(v)); break; } // ROL zp
      case 0x29: this.a = this.setNZ(this.a & this.fetch8()); break; // AND #
      case 0x2a: { const v = (this.a << 1) | this.c; this.c = (v >> 8) & 1; this.a = this.setNZ(v); break; } // ROL A
      case 0x2c: { const v = this.r8(this.fetch16()); this.z = (this.a & v) === 0 ? 1 : 0; this.v = (v >> 6) & 1; this.n = (v >> 7) & 1; break; } // BIT abs
      case 0x30: this.branch(!!this.n); break; // BMI
      case 0x38: this.c = 1; break; // SEC
      case 0x40: this.setStatus(this.pop()); this.pc = this.pop() | (this.pop() << 8); break; // RTI
      case 0x45: this.a = this.setNZ(this.a ^ this.r8(this.fetch8())); break; // EOR zp
      case 0x48: this.push(this.a); break; // PHA
      case 0x49: this.a = this.setNZ(this.a ^ this.fetch8()); break; // EOR #
      case 0x4a: this.c = this.a & 1; this.a = this.setNZ(this.a >> 1); break; // LSR A
      case 0x4c: this.pc = this.fetch16(); break; // JMP abs
      case 0x58: this.i = 0; break; // CLI
      case 0x60: this.pc = ((this.pop() | (this.pop() << 8)) + 1) & 0xffff; break; // RTS
      case 0x68: this.a = this.setNZ(this.pop()); break; // PLA
      case 0x69: { const b = this.fetch8(); const s = this.a + b + this.c; this.v = (~(this.a ^ b) & (this.a ^ s) & 0x80) ? 1 : 0; this.c = s > 255 ? 1 : 0; this.a = this.setNZ(s); break; } // ADC #
      case 0x79: { const a = this.fetch16(); const b = this.r8((a + this.y) & 0xffff); const s = this.a + b + this.c; this.v = (~(this.a ^ b) & (this.a ^ s) & 0x80) ? 1 : 0; this.c = s > 255 ? 1 : 0; this.a = this.setNZ(s); break; } // ADC abs,Y
      case 0x78: this.i = 1; break; // SEI
      case 0x84: this.w8(this.fetch8(), this.y); break; // STY zp
      case 0x85: this.w8(this.fetch8(), this.a); break; // STA zp
      case 0x86: this.w8(this.fetch8(), this.x); break; // STX zp
      case 0x88: this.y = this.setNZ(this.y - 1); break; // DEY
      case 0x8a: this.a = this.setNZ(this.x); break; // TXA
      case 0x8c: this.w8(this.fetch16(), this.y); break; // STY abs
      case 0x8d: this.w8(this.fetch16(), this.a); break; // STA abs
      case 0x8e: this.w8(this.fetch16(), this.x); break; // STX abs
      case 0x90: this.branch(!this.c); break; // BCC
      case 0x91: { const zp = this.fetch8(); const base = this.r8(zp) | (this.r8((zp + 1) & 0xff) << 8); this.w8((base + this.y) & 0xffff, this.a); break; } // STA (zp),Y
      case 0x98: this.a = this.setNZ(this.y); break; // TYA
      case 0x99: { const a = this.fetch16(); this.w8((a + this.y) & 0xffff, this.a); break; } // STA abs,Y
      case 0x9a: this.sp = this.x; break; // TXS
      case 0x9d: { const a = this.fetch16(); this.w8((a + this.x) & 0xffff, this.a); break; } // STA abs,X
      case 0xa0: this.y = this.setNZ(this.fetch8()); break; // LDY #
      case 0xa2: this.x = this.setNZ(this.fetch8()); break; // LDX #
      case 0xa4: this.y = this.setNZ(this.r8(this.fetch8())); break; // LDY zp
      case 0xa5: this.a = this.setNZ(this.r8(this.fetch8())); break; // LDA zp
      case 0xa6: this.x = this.setNZ(this.r8(this.fetch8())); break; // LDX zp
      case 0xa8: this.y = this.setNZ(this.a); break; // TAY
      case 0xa9: this.a = this.setNZ(this.fetch8()); break; // LDA #
      case 0xaa: this.x = this.setNZ(this.a); break; // TAX
      case 0xac: this.y = this.setNZ(this.r8(this.fetch16())); break; // LDY abs
      case 0xad: this.a = this.setNZ(this.r8(this.fetch16())); break; // LDA abs
      case 0xae: this.x = this.setNZ(this.r8(this.fetch16())); break; // LDX abs
      case 0xb0: this.branch(!!this.c); break; // BCS
      case 0xb1: { const zp = this.fetch8(); const base = this.r8(zp) | (this.r8((zp + 1) & 0xff) << 8); this.a = this.setNZ(this.r8((base + this.y) & 0xffff)); break; } // LDA (zp),Y
      case 0xb9: { const a = this.fetch16(); this.a = this.setNZ(this.r8((a + this.y) & 0xffff)); break; } // LDA abs,Y
      case 0xbd: { const a = this.fetch16(); this.a = this.setNZ(this.r8((a + this.x) & 0xffff)); break; } // LDA abs,X
      case 0xc0: this.cmp(this.y, this.fetch8()); break; // CPY #
      case 0xc4: this.cmp(this.y, this.r8(this.fetch8())); break; // CPY zp
      case 0xe4: this.cmp(this.x, this.r8(this.fetch8())); break; // CPX zp
      case 0xc6: { const zp = this.fetch8(); this.w8(zp, this.setNZ(this.r8(zp) - 1)); break; } // DEC zp
      case 0xc8: this.y = this.setNZ(this.y + 1); break; // INY
      case 0xc9: this.cmp(this.a, this.fetch8()); break; // CMP #
      case 0xca: this.x = this.setNZ(this.x - 1); break; // DEX
      case 0xcd: this.cmp(this.a, this.r8(this.fetch16())); break; // CMP abs
      case 0xd0: this.branch(!this.z); break; // BNE
      case 0xd8: this.d = 0; break; // CLD
      case 0xe0: this.cmp(this.x, this.fetch8()); break; // CPX #
      case 0xe6: { const zp = this.fetch8(); this.w8(zp, this.setNZ(this.r8(zp) + 1)); break; } // INC zp
      case 0xe8: this.x = this.setNZ(this.x + 1); break; // INX
      case 0xe9: { const b = this.fetch8() ^ 0xff; const s = this.a + b + this.c; this.v = (~(this.a ^ b) & (this.a ^ s) & 0x80) ? 1 : 0; this.c = s > 255 ? 1 : 0; this.a = this.setNZ(s); break; } // SBC #
      case 0xea: break; // NOP
      case 0xee: { const a = this.fetch16(); this.w8(a, this.setNZ(this.r8(a) + 1)); break; } // INC abs
      case 0xf0: this.branch(!!this.z); break; // BEQ
      default:
        throw new Error(`6502 illegal/unhandled opcode 0x${op.toString(16).padStart(2, "0")} at $${((this.pc - 1) & 0xffff).toString(16)}`);
    }
  }
}

// ============================================================================
// 2. Test 1: NES Interactive Cartridge (.nes)
// ============================================================================
function verifyNesBoot() {
  const nesSong = createNativeSong("nes");
  const { primary: rom } = compileNativeSong(nesSong);
  assert.equal(String.fromCharCode(...rom.subarray(0, 4)), "NES\x1a", "iNES magic");
  assert.equal(rom.length, 16 + 32768 + 8192, "NROM-256 40 KiB size");
  const prg = rom.subarray(16, 16 + 32768);
  const chr = rom.subarray(16 + 32768);
  assert.ok(chr.some((b) => b !== 0), "NES CHR font must contain pixel data");

  const ram = new Uint8Array(0x0800);
  const vram = new Uint8Array(0x4000);
  const palette = new Uint8Array(0x20);
  const ppuRegs = new Uint8Array(8);
  let ppuAddr = 0, ppuLatch = 0, vblankReads = 0;
  let joyState = 0, joyShift = 0, joyStrobe = 0;
  const apuWrites = [];
  let apu4015 = 0xff;

  const cpu = new Cpu6502(
    (addr) => {
      if (addr < 0x2000) return ram[addr & 0x07ff];
      if (addr === 0x2002) {
        ppuLatch = 0;
        // Return VBlank bit set quickly after boot polls
        vblankReads++;
        return vblankReads >= 2 ? 0x80 : 0x00;
      }
      if (addr === 0x4016) {
        const bit = joyStrobe ? (joyState & 1) : (joyShift & 1);
        if (!joyStrobe) joyShift >>= 1;
        return bit;
      }
      if (addr >= 0x8000) return prg[addr - 0x8000];
      return 0;
    },
    (addr, val) => {
      if (addr < 0x2000) { ram[addr & 0x07ff] = val; return; }
      if (addr >= 0x2000 && addr <= 0x2007) {
        const r = addr & 7;
        ppuRegs[r] = val;
        if (r === 6) {
          if (ppuLatch === 0) { ppuAddr = (val & 0x3f) << 8; ppuLatch = 1; }
          else { ppuAddr = (ppuAddr | val) & 0x3fff; ppuLatch = 0; }
        } else if (r === 7) {
          if (ppuAddr >= 0x3f00 && ppuAddr < 0x3f20) palette[ppuAddr - 0x3f00] = val;
          else vram[ppuAddr & 0x3fff] = val;
          ppuAddr = (ppuAddr + ((ppuRegs[0] & 0x04) ? 32 : 1)) & 0x3fff;
        }
        return;
      }
      if (addr === 0x4016) {
        const next = val & 1;
        if (joyStrobe === 1 && next === 0) joyShift = joyState;
        joyStrobe = next;
        return;
      }
      if (addr >= 0x4000 && addr <= 0x4015) {
        apuWrites.push([addr, val]);
        if (addr === 0x4015) apu4015 = val;
      }
    },
  );

  cpu.reset();
  // Run until forever loop (JMP forever = self-jump) or 200k instructions
  for (let i = 0; i < 200000; i++) {
    const prevPc = cpu.pc;
    cpu.step();
    if (cpu.pc === prevPc) break; // Reached main idle loop!
  }
  assert.equal(ppuRegs[0], 0x80, "NES PPU $2000 must enable NMI (0x80)");
  assert.equal(ppuRegs[1], 0x0a, "NES PPU $2001 must enable background (0x0A)");
  assert.equal(palette[0], 0x0f, "NES palette[0] background color loaded");
  assert.equal(palette[1], 0x30, "NES palette[1] text color loaded");
  const ntText = String.fromCharCode(...vram.subarray(0x2080, 0x2080 + 384));
  assert.ok(ntText.includes("LSDJ-NES"), `NES nametable missing LSDJ-NES header: ${ntText.slice(0, 64)}`);
  assert.ok(ntText.includes(nesSong.title.toUpperCase().slice(0, 10)), `NES nametable missing song title ${nesSong.title}`);

  const runNmi = () => {
    const savedPc = cpu.pc;
    cpu.nmi();
    for (let s = 0; s < 4000; s++) {
      cpu.step();
      if (cpu.pc === savedPc) return;
    }
    throw new Error("NES NMI handler did not return cleanly via RTI");
  };

  apuWrites.length = 0;
  for (let f = 0; f < 60; f++) runNmi();
  const regSet = new Set(apuWrites.map(([a]) => a));
  assert.ok(apuWrites.length > 10 && regSet.has(0x4000) && regSet.has(0x4015), `NES 60 NMIs must drive APU $4000-$4015 (got ${apuWrites.length} writes)`);

  // Inject Controller 1 A press (LSB read first = bit 0 in joyState -> ROL places it in bit 7 = 0x80!)
  joyState = 0x01; // A button pressed (first serial bit read)
  runNmi();
  joyState = 0x00;
  const apu4015AfterA = apu4015;
  assert.equal(apu4015AfterA & 0x01, 0, `NES Controller A press must mute CH0 (PU1), got $4015=0x${apu4015AfterA.toString(16)}`);
  // Inject Controller 1 Down (bit 5 -> 0x04), Right (bit 7 -> 0x01), B (bit 1 -> 0x40)
  joyState = 0x20; // Down -> cursor 0 -> 1
  runNmi();
  joyState = 0x00;
  assert.equal(ram[0x16], 1, `NES Controller Down must move cursor to 1 (got ${ram[0x16]})`);
  assert.equal(vram[0x2121], 0x3e, "NES nametable must render '>' cursor at row 5 (PU2)");
  joyState = 0x80; // Right -> transpose 12 -> 13
  runNmi();
  joyState = 0x00;
  assert.equal(ram[0x1c], 13, `NES Controller Right must increment transpose to 13 (got ${ram[0x1c]})`);
  joyState = 0x02; // B -> cycle pulse duty 0 -> 1
  runNmi();
  joyState = 0x00;
  assert.equal(ram[0x1d], 1, `NES Controller B must cycle pulse duty to 1 (got ${ram[0x1d]})`);
  assert.equal(vram[0x21f7], 0x31, "NES nametable must display updated duty digit '1'");
  // Run another frame while playing -> PU1 stays masked off!
  runNmi();
  assert.equal(apu4015 & 0x01, 0, "NES PU1 stays muted across subsequent NMI frames");

  // Inject Controller 1 Start press (5th serial bit read = bit 3 -> ROL places it in bit 4 = 0x10!)
  joyState = 0x08;
  runNmi();
  assert.equal(apu4015, 0x00, `NES Controller Start press must pause and silence $4015=0x00 (got 0x${apu4015.toString(16)})`);
  joyState = 0x00;
  apuWrites.length = 0;
  runNmi();
  assert.equal(apuWrites.length, 0, "NES paused NMI must emit zero APU writes");

  console.log(`[rom-boot] NES .nes PASS (reset=$${(prg[0x7ffc] | (prg[0x7ffd] << 8)).toString(16)}, title="${nesSong.title}", 60-NMI APU ok, A-mute + Start-pause ok)`);
}

// ============================================================================
// 3. Test 2: Commodore 64 Interactive Program (.prg)
// ============================================================================
function verifySidPrgBoot() {
  const sidSong = createNativeSong("sid");
  const { secondary: prg } = compileNativeSong(sidSong);
  assert.equal(prg[0] | (prg[1] << 8), 0x0801, "C64 PRG load address must be $0801");
  // Verify BASIC stub: 10 SYS 2061 (0x9E token followed by "2061")
  assert.equal(prg[6], 0x9e, "C64 BASIC SYS token at $0805");
  const sysTxt = String.fromCharCode(...prg.subarray(7, 11));
  assert.equal(sysTxt, "2061", "C64 BASIC stub must invoke SYS 2061 ($080D)");

  const mem = new Uint8Array(0x10000);
  mem.set(prg.subarray(2), 0x0801);
  let d012Reads = 0;
  let joy2 = 0xff; // active-low (0xFF = nothing pressed)
  let keysDC01 = 0xff; // active-low keyboard/aux row ($DC01: bit0=V1 mute, bit1=V2 mute, bit2=V3 mute, bit3=filter mode)
  const sidWrites = [];

  const cpu = new Cpu6502(
    (addr) => {
      if (addr === 0xd012) {
        d012Reads++;
        // Alternate 0xE0 and 0xF0 so raster wait loops exit cleanly every frame
        return (d012Reads & 1) ? 0xe0 : 0xf0;
      }
      if (addr === 0xdc00) return joy2;
      if (addr === 0xdc01) return keysDC01;
      return mem[addr];
    },
    (addr, val) => {
      mem[addr] = val;
      if (addr >= 0xd400 && addr <= 0xd418) sidWrites.push([addr, val]);
    },
  );
  cpu.pc = 0x080d;
  cpu.sp = 0xfd;

  // Run init until first raster wait poll (capture exact `frame:` loop address)
  let framePc = 0;
  for (let s = 0; s < 40000; s++) {
    const prevPc = cpu.pc;
    cpu.step();
    if (d012Reads === 1) { framePc = prevPc; break; }
  }
  const waitRasterFrame = () => {
    const startReads = d012Reads;
    for (let s = 0; s < 30000; s++) {
      cpu.step();
      if (d012Reads >= startReads + 2 && cpu.pc === framePc) return;
    }
    throw new Error("C64 PRG frame loop stalled");
  };
  assert.equal(mem[0xd020], 0x00, "C64 border $D020 must be initialized");
  assert.equal(mem[0xd021], 0x00, "C64 bg $D021 must be initialized");
  assert.equal(mem[0xd800], 0x07, "C64 color RAM $D800 must be amber (7)");
  const fromScr = (b) => (b >= 1 && b <= 26 ? String.fromCharCode(b + 0x40) : b === 0x20 ? " " : b >= 0x30 && b <= 0x39 ? String.fromCharCode(b) : b === 0x2d ? "-" : " ");
  const scrTxt = Array.from(mem.subarray(0x04a0, 0x04a0 + 240), fromScr).join("");
  assert.ok(scrTxt.includes("LSDJ-SID"), `C64 screen RAM missing LSDJ-SID PETSCII header: "${scrTxt.slice(0, 48)}"`);

  assert.equal(mem[0xd418], 0x1f, "C64 init() must set SID $D418 = modeBits | 0x0F (0x1F)");
  sidWrites.length = 0;
  for (let f = 0; f < 30; f++) waitRasterFrame();
  const sidRegs = new Set(sidWrites.map(([a]) => a));
  assert.ok(sidWrites.length > 20 && sidRegs.has(0xd400) && sidRegs.has(0xd416), `C64 30 frames must drive SID $D400-$D417 (got ${sidWrites.length} writes)`);

  // Inject Joy2 Right (bit 3 low) -> enables live override and increments cutoff $D416 past baseFcHi
  const fcBase = mem[0x03];
  const resBase = mem[0x04];
  joy2 = 0xff & ~0x08;
  waitRasterFrame();
  assert.equal(mem[0xd416], (fcBase + 1) & 0xff, "C64 Joy2 Right must increment $D416 cutoff");

  // Inject Joy2 Left (bit 2 low) -> cutoff $D416 decrements back to fcBase
  joy2 = 0xff & ~0x04;
  waitRasterFrame();
  assert.equal(mem[0xd416], fcBase, "C64 Joy2 Left must decrement $D416 cutoff");

  // Inject Joy2 Down (bit 1 low) -> resonance high nibble in $D417 decrements
  joy2 = 0xff & ~0x02;
  waitRasterFrame();
  assert.equal((mem[0xd417] >> 4) & 0x0f, Math.max(0, resBase - 1), "C64 Joy2 Down must decrement $D417 resonance");

  // Inject Joy2 Up (bit 0 low) -> resonance restores
  joy2 = 0xff & ~0x01;
  waitRasterFrame();
  assert.equal((mem[0xd417] >> 4) & 0x0f, resBase, "C64 Joy2 Up must increment $D417 resonance");

  // Inject keyboard $DC01 bit 3 (filter mode cycle LP -> BP) & bit 0 (mute voice 1)
  joy2 = 0xff;
  keysDC01 = 0xff & ~0x08;
  waitRasterFrame();
  assert.equal(mem[0xd418], 0x2f, `C64 F key must cycle filter mode to BP ($D418=0x2F, got 0x${mem[0xd418].toString(16)})`);
  assert.equal(mem[0x0599], 2, "C64 VIC-II screen RAM must update filter indicator to 'B'"); // 'B'=2
  keysDC01 = 0xff & ~0x01;
  waitRasterFrame();
  assert.equal(mem[0xd404], 0x00, "C64 key '1' must mute Voice 1 gate ($D404=0x00)");
  assert.equal(mem[0x059d], 0x2d, "C64 VIC-II screen RAM must show '-' for muted Voice 1");
  keysDC01 = 0xff;

  // Inject Joy2 Fire (bit 4 low) -> pauses ($D418 == 0)
  joy2 = 0xff & ~0x10;
  waitRasterFrame();
  assert.equal(mem[0xd418], 0x00, `C64 Joy2 Fire must pause and silence $D418=0x00 (got 0x${mem[0xd418].toString(16)})`);

  // Release Fire, then press Fire again -> restores current filter mode (BP=0x2F)
  joy2 = 0xff;
  waitRasterFrame();
  joy2 = 0xff & ~0x10;
  waitRasterFrame();
  assert.equal(mem[0xd418], 0x2f, `C64 second Joy2 Fire must unpause and restore $D418=0x2F (got 0x${mem[0xd418].toString(16)})`);

  console.log(`[rom-boot] C64 .prg PASS (SYS 2061, PETSCII ok, 30-frame SID ok, Joy2 L/R/U/D/Fire ok)`);
}

// ============================================================================
// 4. Minimal Z80 Core (SMS .sms)
// ============================================================================
class CpuZ80 {
  constructor(read, write, inPort, outPort) {
    this.read = read; this.write = write; this.inPort = inPort; this.outPort = outPort;
    this.a = 0; this.b = 0; this.c = 0; this.d = 0; this.e = 0; this.h = 0; this.l = 0;
    this.f = 0; this.sp = 0xdff0; this.pc = 0; this.iff = 0; this.halted = false;
    this.afStack = [];
  }
  get hl() { return (this.h << 8) | this.l; }
  set hl(v) { this.h = (v >> 8) & 0xff; this.l = v & 0xff; }
  get de() { return (this.d << 8) | this.e; }
  set de(v) { this.d = (v >> 8) & 0xff; this.e = v & 0xff; }
  get bc() { return (this.b << 8) | this.c; }
  set bc(v) { this.b = (v >> 8) & 0xff; this.c = v & 0xff; }
  setZ(v) { const r = v & 0xff; this.f = r === 0 ? 0x40 : 0x00; return r; }
  get z() { return (this.f & 0x40) !== 0; }
  f8() { const v = this.read(this.pc) & 0xff; this.pc = (this.pc + 1) & 0xffff; return v; }
  f16() { const lo = this.f8(); const hi = this.f8(); return lo | (hi << 8); }
  push16(v) { this.sp = (this.sp - 1) & 0xffff; this.write(this.sp, (v >> 8) & 0xff); this.sp = (this.sp - 1) & 0xffff; this.write(this.sp, v & 0xff); }
  pop16() { const lo = this.read(this.sp) & 0xff; this.sp = (this.sp + 1) & 0xffff; const hi = this.read(this.sp) & 0xff; this.sp = (this.sp + 1) & 0xffff; return lo | (hi << 8); }
  irq38() { this.halted = false; this.push16(this.pc); this.pc = 0x0038; }
  step() {
    const op = this.f8();
    switch (op) {
      case 0x00: break; // NOP
      case 0x01: this.bc = this.f16(); break; // LD BC,nn
      case 0x06: this.b = this.f8(); break; // LD B,n
      case 0x0b: this.bc = (this.bc - 1) & 0xffff; break; // DEC BC
      case 0x0e: this.c = this.f8(); break; // LD C,n
      case 0x10: { const r = this.f8(); const off = r & 0x80 ? r - 256 : r; this.b = (this.b - 1) & 0xff; if (this.b !== 0) this.pc = (this.pc + off) & 0xffff; break; } // DJNZ
      case 0x11: this.de = this.f16(); break; // LD DE,nn
      case 0x16: this.d = this.f8(); break; // LD D,n
      case 0x18: { const r = this.f8(); this.pc = (this.pc + (r & 0x80 ? r - 256 : r)) & 0xffff; break; } // JR
      case 0x19: this.hl = (this.hl + this.de) & 0xffff; break; // ADD HL,DE
      case 0x20: { const r = this.f8(); if (!this.z) this.pc = (this.pc + (r & 0x80 ? r - 256 : r)) & 0xffff; break; } // JR NZ
      case 0x21: this.hl = this.f16(); break; // LD HL,nn
      case 0x23: this.hl = (this.hl + 1) & 0xffff; break; // INC HL
      case 0x26: this.h = this.f8(); break; // LD H,n
      case 0x28: { const r = this.f8(); if (this.z) this.pc = (this.pc + (r & 0x80 ? r - 256 : r)) & 0xffff; break; } // JR Z
      case 0x29: this.hl = (this.hl + this.hl) & 0xffff; break; // ADD HL,HL
      case 0x2f: this.a = (~this.a) & 0xff; break; // CPL
      case 0x31: this.sp = this.f16(); break; // LD SP,nn
      case 0x32: this.write(this.f16(), this.a); break; // LD (nn),A
      case 0x3a: this.a = this.read(this.f16()) & 0xff; break; // LD A,(nn)
      case 0x3c: this.a = this.setZ(this.a + 1); break; // INC A
      case 0x3d: this.a = this.setZ(this.a - 1); break; // DEC A
      case 0x3e: this.a = this.f8(); break; // LD A,n
      case 0x46: this.b = this.read(this.hl) & 0xff; break; // LD B,(HL)
      case 0x47: this.b = this.a; break; // LD B,A
      case 0x4e: this.c = this.read(this.hl) & 0xff; break; // LD C,(HL)
      case 0x4f: this.c = this.a; break; // LD C,A
      case 0x56: this.d = this.read(this.hl) & 0xff; break; // LD D,(HL)
      case 0x5e: this.e = this.read(this.hl) & 0xff; break; // LD E,(HL)
      case 0x5f: this.e = this.a; break; // LD E,A
      case 0x6f: this.l = this.a; break; // LD L,A
      case 0x76: this.halted = true; break; // HALT
      case 0x78: this.a = this.b; break; // LD A,B
      case 0x79: this.a = this.c; break; // LD A,C
      case 0x7e: this.a = this.read(this.hl) & 0xff; break; // LD A,(HL)
      case 0x86: this.a = this.setZ(this.a + (this.read(this.hl) & 0xff)); break; // ADD A,(HL)
      case 0xa0: this.a = this.setZ(this.a & this.b); break; // AND B
      case 0xa6: this.a = this.setZ(this.a & (this.read(this.hl) & 0xff)); break; // AND (HL)
      case 0xa8: this.a = this.setZ(this.a ^ this.b); break; // XOR B
      case 0xaf: this.a = this.setZ(0); break; // XOR A
      case 0xb1: this.a = this.setZ(this.a | this.c); break; // OR C
      case 0xb3: this.a = this.setZ(this.a | this.e); break; // OR E
      case 0xb7: this.setZ(this.a); break; // OR A
      case 0xb9: this.setZ(this.a - this.c); break; // CP C
      case 0xba: this.setZ(this.a - this.d); break; // CP D
      case 0x0f: this.a = ((this.a >> 1) | ((this.a & 1) << 7)) & 0xff; break; // RRCA
      case 0xc1: this.bc = this.pop16(); break; // POP BC
      case 0xc5: this.push16(this.bc); break; // PUSH BC
      case 0xc6: this.a = this.setZ(this.a + this.f8()); break; // ADD A,n
      case 0xca: { const t = this.f16(); if (this.z) this.pc = t; break; } // JP Z,nn
      case 0xc3: this.pc = this.f16(); break; // JP nn
      case 0xc9: this.pc = this.pop16(); break; // RET
      case 0xcd: { const t = this.f16(); this.push16(this.pc); this.pc = t; break; } // CALL nn
      case 0xd1: this.de = this.pop16(); break; // POP DE
      case 0xd3: this.outPort(this.f8(), this.a); break; // OUT (n),A
      case 0xd5: this.push16(this.de); break; // PUSH DE
      case 0xd6: this.a = this.setZ(this.a - this.f8()); break; // SUB n
      case 0xdb: this.a = this.inPort(this.f8()) & 0xff; break; // IN A,(n)
      case 0xe1: this.hl = this.pop16(); break; // POP HL
      case 0xe5: this.push16(this.hl); break; // PUSH HL
      case 0xe6: this.a = this.setZ(this.a & this.f8()); break; // AND n
      case 0xeb: { const t = this.hl; this.hl = this.de; this.de = t; break; } // EX DE,HL
      case 0xed: {
        const sub = this.f8();
        if (sub === 0x56) break; // IM 1
        if (sub === 0x4d) { this.pc = this.pop16(); break; } // RETI
        throw new Error(`Z80 unhandled ED ${sub.toString(16)}`);
      }
      case 0xee: this.a = this.setZ(this.a ^ this.f8()); break; // XOR n
      case 0xf6: this.a = this.setZ(this.a | this.f8()); break; // OR n
      case 0xf1: { const af = this.afStack.pop() || 0; this.a = af >> 8; this.f = af & 0xff; break; } // POP AF
      case 0xf3: this.iff = 0; break; // DI
      case 0xf5: this.afStack.push((this.a << 8) | this.f); break; // PUSH AF
      case 0xfb: this.iff = 1; break; // EI
      case 0xfe: this.setZ(this.a - this.f8()); break; // CP n
      default:
        throw new Error(`Z80 illegal/unhandled opcode 0x${op.toString(16).padStart(2, "0")} at $${((this.pc - 1) & 0xffff).toString(16)}`);
    }
  }
}

// ============================================================================
// 5. Test 3: Sega Master System Cartridge (.sms)
// ============================================================================
function verifySmsBoot() {
  const smsSong = createNativeSong("sms");
  const { primary: rom } = compileNativeSong(smsSong);
  assert.equal(rom.length, 32768, "SMS ROM size 32 KiB");
  assert.equal(String.fromCharCode(...rom.subarray(0x7ff0, 0x7ff8)), "TMR SEGA", "TMR SEGA header");

  const ram = new Uint8Array(0x2000);
  const vram = new Uint8Array(0x4000);
  const cram = new Uint8Array(0x20);
  const vdpRegs = new Uint8Array(16);
  let vdpLatch = 0, vdpFirst = 0, vdpCode = 0, vdpAddr = 0;
  let joyDC = 0xff;
  const psgWrites = [];

  const cpu = new CpuZ80(
    (a) => (a < 0x8000 ? rom[a] : a >= 0xc000 && a < 0xe000 ? ram[a - 0xc000] : 0),
    (a, v) => { if (a >= 0xc000 && a < 0xe000) ram[a - 0xc000] = v; },
    (p) => (p === 0xdc ? joyDC : p === 0xbf ? 0x80 : 0),
    (p, v) => {
      if (p === 0x7f) { psgWrites.push(v); return; }
      if (p === 0xbf) {
        if (vdpLatch === 0) { vdpFirst = v; vdpLatch = 1; }
        else {
          vdpLatch = 0;
          vdpCode = (v >> 6) & 3;
          vdpAddr = ((v & 0x3f) << 8) | vdpFirst;
          if (vdpCode === 2) vdpRegs[v & 0x0f] = vdpFirst;
        }
      } else if (p === 0xbe) {
        vdpLatch = 0;
        if (vdpCode === 3) cram[vdpAddr & 0x1f] = v;
        else vram[vdpAddr & 0x3fff] = v;
        vdpAddr = (vdpAddr + 1) & 0x3fff;
      }
    },
  );

  // Run init until first HALT
  for (let i = 0; i < 60000 && !cpu.halted; i++) cpu.step();
  assert.equal(cpu.halted, true, "SMS must initialize VDP and reach HALT");
  assert.equal(vdpRegs[0], 0x04, "SMS VDP Mode 4 bit set (reg 0)");
  assert.equal(vdpRegs[1], 0xe0, "SMS VDP Reg 1 must enable display + VBlank IRQ (0xE0)");
  assert.equal(cram[0], 0x10, "SMS CRAM[0] bg color");
  assert.equal(cram[1], 0x3f, "SMS CRAM[1] white text");
  assert.ok(vram.subarray(0, 2048).some((b) => b !== 0), "SMS 2048-byte VRAM font must contain glyph data");

  // Name Table at $3880 (2 bytes per cell: tileIdx + 0x00 attr; tileIdx = ASCII - 0x20)
  let nameTxt = "";
  for (let i = 0; i < 160; i++) nameTxt += String.fromCharCode((vram[0x3880 + i * 2] + 0x20) & 0x7f);
  assert.ok(nameTxt.includes("LSDJ-SMS"), `SMS Name Table missing LSDJ-SMS header: "${nameTxt.slice(0, 48)}"`);

  const runFrame = () => {
    cpu.irq38();
    for (let s = 0; s < 5000; s++) {
      cpu.step();
      if (cpu.halted) return;
    }
    throw new Error("SMS frame did not return to HALT");
  };

  psgWrites.length = 0;
  for (let f = 0; f < 30; f++) runFrame();
  assert.ok(psgWrites.length > 20, `SMS 30 VBlank frames must write SN76489 PSG $7F (got ${psgWrites.length})`);

  // Test SMS interactive D-pad editor: Down -> cursor=1, Right -> transpose=13, BTN2 -> mute SQ2 (0xBF)
  joyDC = 0xff & ~0x02; // Down
  runFrame();
  assert.equal(ram[0x0003], 1, `SMS Down must move cursor to 1 (got ${ram[0x0003]})`);
  assert.equal(vram[0x39c0], 0x3e - 0x20, "SMS VDP Name Table must render '>' cursor at row 5 (SQ2)");
  joyDC = 0xff & ~0x08; // Right
  runFrame();
  assert.equal(ram[0x0005], 13, `SMS Right must increment transpose to 13 (got ${ram[0x0005]})`);
  psgWrites.length = 0;
  joyDC = 0xff & ~0x20; // BTN2 -> mute SQ2
  runFrame();
  assert.equal(ram[0x0004] & 0x02, 0, "SMS BTN2 must mute SQ2 bit in $C004");
  assert.ok(psgWrites.includes(0xbf), "SMS BTN2 mute must emit PSG attenuation 0xBF for SQ2");
  assert.equal(vram[0x39c0 + 0x0e], 0x2d - 0x20, "SMS VDP Name Table must show '-' for muted SQ2");
  joyDC = 0xff;

  // Inject Joypad $DC BTN1 (bit 4 active-low) -> must silence PSG (0x9F/0xBF/0xDF/0xFF) and pause!
  psgWrites.length = 0;
  joyDC = 0xff & ~0x10;
  runFrame();
  const tail = psgWrites.slice(-4);
  assert.deepEqual(tail, [0x9f, 0xbf, 0xdf, 0xff], `SMS BTN1 must silence PSG [0x9F,0xBF,0xDF,0xFF] (got ${tail.map((x) => "0x" + x.toString(16))})`);
  joyDC = 0xff;
  psgWrites.length = 0;
  runFrame();
  assert.equal(psgWrites.length, 0, "SMS paused frame must emit zero PSG writes");

  console.log(`[rom-boot] SMS .sms PASS (TMR SEGA, VDP Mode 4 + font + name table ok, 30-VBlank PSG ok, BTN1 pause ok)`);
}

// ============================================================================
// 6. Minimal Motorola 68000 Core (Genesis .md)
// ============================================================================
class Cpu68k {
  constructor(readB, readW, readL, writeB, writeW, writeL) {
    this.rB = readB; this.rW = readW; this.rL = readL;
    this.wB = writeB; this.wW = writeW; this.wL = writeL;
    this.d = new Uint32Array(8);
    this.a = new Uint32Array(8);
    this.pc = 0; this.sr = 0x2700; this.z = 0; this.n = 0;
  }
  fW() { const v = this.rW(this.pc) & 0xffff; this.pc = (this.pc + 2) >>> 0; return v; }
  fL() { const v = this.rL(this.pc) >>> 0; this.pc = (this.pc + 4) >>> 0; return v; }
  s16(v) { return (v & 0x8000) ? v - 0x10000 : v; }
  s8(v) { return (v & 0x80) ? v - 0x100 : v; }
  setZNB(v) { const r = v & 0xff; this.z = r === 0 ? 1 : 0; this.n = (r >> 7) & 1; }
  setZNW(v) { const r = v & 0xffff; this.z = r === 0 ? 1 : 0; this.n = (r >> 15) & 1; }
  reset() { this.a[7] = this.rL(0x000000); this.pc = this.rL(0x000004); }
  step() {
    const op = this.fW();
    if (op === 0x4e71) return; // NOP
    if (op === 0x4e75) { this.pc = this.rL(this.a[7]); this.a[7] = (this.a[7] + 4) >>> 0; return; } // RTS
    if (op === 0x46fc) { this.sr = this.fW(); return; } // MOVE #imm, SR
    if ((op & 0xf100) === 0x7000) { // MOVEQ #imm, Dn
      const dn = (op >> 9) & 7;
      const val = this.s8(op & 0xff) >>> 0;
      this.d[dn] = val; this.z = val === 0 ? 1 : 0; this.n = (val & 0x80000000) ? 1 : 0; return;
    }
    if ((op & 0xf1ff) === 0x41f9) { this.a[(op >> 9) & 7] = this.fL(); return; } // LEA abs.L, An
    if ((op & 0xf1ff) === 0x41f8) { this.a[(op >> 9) & 7] = this.s16(this.fW()) >>> 0; return; } // LEA abs.W, An
    if (op === 0x13fc) { const v = this.fW() & 0xff; this.wB(this.fL(), v); return; } // MOVE.B #imm, abs.L
    if (op === 0x33fc) { const v = this.fW(); this.wW(this.fL(), v); return; } // MOVE.W #imm, abs.L
    if (op === 0x23fc) { const v = this.fL(); this.wL(this.fL(), v); return; } // MOVE.L #imm, abs.L
    if ((op & 0xf1ff) === 0x1039) { const dn = (op >> 9) & 7; const v = this.rB(this.fL()) & 0xff; this.d[dn] = (this.d[dn] & 0xffffff00) | v; this.setZNB(v); return; } // MOVE.B abs.L, Dn
    if ((op & 0xf1ff) === 0x303c) { const dn = (op >> 9) & 7; const v = this.fW(); this.d[dn] = (this.d[dn] & 0xffff0000) | v; this.setZNW(v); return; } // MOVE.W #imm, Dn
    if ((op & 0xf1c0) === 0x3040 && (op & 0x3f) === 0x3c) { this.a[(op >> 9) & 7] = this.fW(); return; }
    if ((op & 0xfff8) === 0x0240) { const dn = op & 7; const imm = this.fW(); this.d[dn] = (this.d[dn] & 0xffff0000) | (this.d[dn] & imm & 0xffff); this.setZNW(this.d[dn]); return; } // ANDI.W #imm, Dn
    if ((op & 0xfff8) === 0x0a40) { const dn = op & 7; const imm = this.fW(); this.d[dn] = (this.d[dn] & 0xffff0000) | ((this.d[dn] ^ imm) & 0xffff); this.setZNW(this.d[dn]); return; } // EORI.W #imm, Dn
    if ((op & 0xfff8) === 0x4640) { const dn = op & 7; this.d[dn] = (this.d[dn] & 0xffff0000) | ((~this.d[dn]) & 0xffff); this.setZNW(this.d[dn]); return; } // NOT.W Dn
    if ((op & 0xf1f8) === 0xc040) { const dst = (op >> 9) & 7; const src = op & 7; const r = (this.d[dst] & this.d[src]) & 0xffff; this.d[dst] = (this.d[dst] & 0xffff0000) | r; this.setZNW(r); return; } // AND.W Ds, Dd
    if ((op & 0xf1f8) === 0x3000) { const dst = (op >> 9) & 7; const src = op & 7; const r = this.d[src] & 0xffff; this.d[dst] = (this.d[dst] & 0xffff0000) | r; this.setZNW(r); return; } // MOVE.W Ds, Dd
    if ((op & 0xf1f8) === 0x1018) { const dn = (op >> 9) & 7; const an = op & 7; const v = this.rB(this.a[an]) & 0xff; this.a[an] = (this.a[an] + 1) >>> 0; this.d[dn] = (this.d[dn] & 0xffffff00) | v; this.setZNB(v); return; } // MOVE.B (An)+, Dn
    if ((op & 0xf1f8) === 0x1010) { const dn = (op >> 9) & 7; const an = op & 7; const v = this.rB(this.a[an]) & 0xff; this.d[dn] = (this.d[dn] & 0xffffff00) | v; this.setZNB(v); return; } // MOVE.B (An), Dn
    if ((op & 0xf1f8) === 0x1030) { const dn = (op >> 9) & 7; const an = op & 7; const ext = this.fW(); const xn = (ext >> 12) & 7; const v = this.rB((this.a[an] + (this.d[xn] & 0xffff) + this.s8(ext & 0xff)) >>> 0) & 0xff; this.d[dn] = (this.d[dn] & 0xffffff00) | v; this.setZNB(v); return; } // MOVE.B (d8,An,Xn), Dn
    if ((op & 0xf1f8) === 0x3018) { const dn = (op >> 9) & 7; const an = op & 7; const v = this.rW(this.a[an]); this.a[an] = (this.a[an] + 2) >>> 0; this.d[dn] = (this.d[dn] & 0xffff0000) | v; this.setZNW(v); return; } // MOVE.W (An)+, Dn
    if ((op & 0xf1f8) === 0x3010) { const dn = (op >> 9) & 7; const an = op & 7; const v = this.rW(this.a[an]); this.d[dn] = (this.d[dn] & 0xffff0000) | v; this.setZNW(v); return; } // MOVE.W (An), Dn
    if ((op & 0xf1f8) === 0x3080) { const an = (op >> 9) & 7; const dn = op & 7; this.wW(this.a[an], this.d[dn] & 0xffff); return; } // MOVE.W Dn, (An)
    if ((op & 0xf1f8) === 0x1080) { const an = (op >> 9) & 7; const dn = op & 7; this.wB(this.a[an], this.d[dn] & 0xff); return; } // MOVE.B Dn, (An)
    if ((op & 0xf1f8) === 0x1140) { const an = (op >> 9) & 7; const dn = op & 7; const disp = this.s16(this.fW()); this.wB((this.a[an] + disp) >>> 0, this.d[dn] & 0xff); return; } // MOVE.B Dn, d16(An)
    if ((op & 0xf1ff) === 0x10bc) { const an = (op >> 9) & 7; this.wB(this.a[an], this.fW() & 0xff); return; } // MOVE.B #imm, (An)
    if ((op & 0xf1f8) === 0x2098) { const ad = (op >> 9) & 7; const as = op & 7; this.wL(this.a[ad], this.rL(this.a[as])); this.a[as] = (this.a[as] + 4) >>> 0; return; } // MOVE.L (As)+, (Ad)
    if ((op & 0xf1ff) === 0x206c) { const dst = (op >> 9) & 7; const disp = this.s16(this.fW()); this.a[dst] = this.rL((this.a[4] + disp) >>> 0); return; } // MOVEA.L d16(a4), Ad
    if ((op & 0xf1f8) === 0xd0c0) { const an = (op >> 9) & 7; const dn = op & 7; this.a[an] = (this.a[an] + this.s16(this.d[dn] & 0xffff)) >>> 0; return; } // ADDA.W Dn, An
    if ((op & 0xf1f8) === 0x5040) { const dn = op & 7; const q = ((op >> 9) & 7) || 8; this.d[dn] = (this.d[dn] & 0xffff0000) | ((this.d[dn] + q) & 0xffff); this.setZNW(this.d[dn]); return; } // ADDQ.W #q, Dn
    if ((op & 0xfff8) === 0x0640) { const dn = op & 7; const imm = this.fW(); this.d[dn] = (this.d[dn] & 0xffff0000) | ((this.d[dn] + imm) & 0xffff); this.setZNW(this.d[dn]); return; } // ADDI.W #imm, Dn
    if ((op & 0xf1f8) === 0xe148) { const dn = op & 7; const sh = ((op >> 9) & 7) || 8; const r = (this.d[dn] << sh) & 0xffff; this.d[dn] = (this.d[dn] & 0xffff0000) | r; this.setZNW(r); return; } // LSL.W #imm, Dn
    if ((op & 0xf1f8) === 0xe128) { const cnt = this.d[(op >> 9) & 7] & 63; const dn = op & 7; const r = ((this.d[dn] & 0xff) << cnt) & 0xff; this.d[dn] = (this.d[dn] & 0xffffff00) | r; this.setZNB(r); return; } // LSL.B Dm, Dn
    if ((op & 0xf1f8) === 0xb100) { const src = (op >> 9) & 7; const dst = op & 7; const r = ((this.d[dst] ^ this.d[src]) & 0xff); this.d[dst] = (this.d[dst] & 0xffffff00) | r; this.setZNB(r); return; } // EOR.B Dm, Dn
    if ((op & 0xfff8) === 0x13c0) { const dn = op & 7; const addr = this.fL(); this.wB(addr, this.d[dn] & 0xff); return; } // MOVE.B Dn, (xxx).L
    if ((op & 0xfff8) === 0x0c00) { const dn = op & 7; const imm = this.fW() & 0xff; this.setZNB((this.d[dn] & 0xff) - imm); return; } // CMPI.B #imm, Dn
    if ((op & 0xfff8) === 0x4a00) { const dn = op & 7; this.setZNB(this.d[dn] & 0xff); return; } // TST.B Dn
    if ((op & 0xfff8) === 0x0800) { const dn = op & 7; const bit = this.fW() & 31; this.z = ((this.d[dn] >>> bit) & 1) === 0 ? 1 : 0; return; } // BTST #imm, Dn
    if ((op & 0xfff8) === 0x0810) { const an = op & 7; const bit = this.fW() & 7; this.z = ((this.rB(this.a[an]) >>> bit) & 1) === 0 ? 1 : 0; return; } // BTST #imm, (An)
    if ((op & 0xfff8) === 0x51c8) { const dn = op & 7; const disp = this.s16(this.fW()); const c = (this.d[dn] - 1) & 0xffff; this.d[dn] = (this.d[dn] & 0xffff0000) | c; if (c !== 0xffff) this.pc = (this.pc - 2 + disp) >>> 0; return; } // DBRA
    if ((op & 0xff00) === 0x6000) { const d = op & 0xff; const disp = d === 0 ? this.s16(this.fW()) : this.s8(d); this.pc = (this.pc - (d === 0 ? 2 : 0) + disp) >>> 0; return; } // BRA
    if ((op & 0xff00) === 0x6100) { const d = op & 0xff; const disp = d === 0 ? this.s16(this.fW()) : this.s8(d); const base = this.pc - (d === 0 ? 2 : 0); this.a[7] = (this.a[7] - 4) >>> 0; this.wL(this.a[7], this.pc); this.pc = (base + disp) >>> 0; return; } // BSR
    if ((op & 0xff00) === 0x6700) { const d = op & 0xff; const disp = d === 0 ? this.s16(this.fW()) : this.s8(d); const base = this.pc - (d === 0 ? 2 : 0); if (this.z) this.pc = (base + disp) >>> 0; return; } // BEQ
    if ((op & 0xff00) === 0x6600) { const d = op & 0xff; const disp = d === 0 ? this.s16(this.fW()) : this.s8(d); const base = this.pc - (d === 0 ? 2 : 0); if (!this.z) this.pc = (base + disp) >>> 0; return; } // BNE
    throw new Error(`68000 illegal/unhandled opcode 0x${op.toString(16).padStart(4, "0")} at $${((this.pc - 2) >>> 0).toString(16)}`);
  }
}

// ============================================================================
// 7. Test 4: Sega Genesis / Mega Drive Cartridge (.md)
// ============================================================================
function verifyGenesisBoot() {
  const genSong = createNativeSong("gen");
  const { primary: rom } = compileNativeSong(genSong);
  assert.equal(rom.length, 131072, "Genesis ROM size 128 KiB");
  assert.equal(String.fromCharCode(...rom.subarray(0x100, 0x110)), "SEGA MEGA DRIVE ", "Mega Drive header");

  const ram = new Uint8Array(0x10000);
  const vram = new Uint8Array(0x10000);
  const cram = new Uint8Array(0x80);
  const vdpRegs = [];
  let vdpTarget = "none", vdpAddr = 0, vdpWordHi = 0, vdpPending = false;
  let tmss = 0, z80Bus = 0, z80Reset = 0, vblankReads = 0, vbBit = 0;
  let pad1Data = 0x7f; // TH=1 default, all buttons released (1=released)
  let pad1Th = 0x40;
  let pad1PressA = false;
  let pad1HiMask = 0x00; // active-high bits pressed when TH=1 (0=U, 1=D, 2=L, 3=R, 4=B, 5=C)
  const ymWrites = [];
  const psgWrites = [];

  const handleVdpCtrlW = (w) => {
    if (!vdpPending && (w & 0xc000) === 0x8000) {
      vdpRegs.push(w);
      return;
    }
    if (!vdpPending) { vdpWordHi = w; vdpPending = true; return; }
    vdpPending = false;
    const cmd = ((vdpWordHi << 16) | w) >>> 0;
    const cd = ((cmd >>> 30) & 3) | (((cmd >>> 4) & 3) << 2);
    vdpAddr = (((cmd >>> 16) & 0x3fff) | ((cmd & 0x03) << 14)) & 0xffff;
    vdpTarget = cd === 1 ? "vram" : cd === 3 ? "cram" : "other";
  };

  const handleVdpDataW = (w) => {
    if (vdpTarget === "vram") {
      vram[vdpAddr] = (w >> 8) & 0xff;
      vram[(vdpAddr + 1) & 0xffff] = w & 0xff;
      vdpAddr = (vdpAddr + 2) & 0xffff;
    } else if (vdpTarget === "cram") {
      cram[vdpAddr & 0x7f] = (w >> 8) & 0xff;
      cram[(vdpAddr + 1) & 0x7f] = w & 0xff;
      vdpAddr = (vdpAddr + 2) & 0x7f;
    }
  };

  const readB = (a) => {
    if (a < rom.length) return rom[a];
    if (a >= 0xff0000 && a <= 0xffffff) return ram[a - 0xff0000];
    if (a === 0xa10001) return 0x01; // non-zero -> triggers TMSS write
    if (a === 0xa10003) {
      if ((pad1Th & 0x40) === 0) return pad1PressA ? (0x33 & ~0x10) : 0x33;
      return (0x7f & ~pad1HiMask) & 0xff;
    }
    if (a >= 0xa04000 && a <= 0xa04003) return 0x00; // YM2612 ready
    return 0;
  };
  const readW = (a) => {
    if (a === 0xc00004) {
      vblankReads++;
      // Toggle bit 3 every 2 reads so vb_wait0 & vb_wait1 exit cleanly
      vbBit = (Math.floor(vblankReads / 2) & 1) ? 0x08 : 0x00;
      return vbBit;
    }
    return ((readB(a) << 8) | readB(a + 1)) & 0xffff;
  };
  const readL = (a) => (((readW(a) << 16) | readW(a + 2)) >>> 0);
  const writeB = (a, v) => {
    if (a >= 0xff0000 && a <= 0xffffff) { ram[a - 0xff0000] = v; return; }
    if (a === 0xa10003) { pad1Th = v; return; }
    if (a === 0xa10009) return;
    if (a >= 0xa04000 && a <= 0xa04003) { ymWrites.push([a, v]); return; }
    if (a === 0xc00011) { psgWrites.push(v); return; }
  };
  const writeW = (a, v) => {
    if (a === 0xa11100) { z80Bus = v; return; }
    if (a === 0xa11200) { z80Reset = v; return; }
    if (a === 0xc00004) { handleVdpCtrlW(v); return; }
    if (a === 0xc00000) { handleVdpDataW(v); return; }
    writeB(a, (v >> 8) & 0xff); writeB(a + 1, v & 0xff);
  };
  const writeL = (a, v) => {
    if (a === 0xa14000) { tmss = v >>> 0; return; }
    if (a === 0xc00004) { handleVdpCtrlW((v >>> 16) & 0xffff); handleVdpCtrlW(v & 0xffff); return; }
    if (a === 0xc00000) { handleVdpDataW((v >>> 16) & 0xffff); handleVdpDataW(v & 0xffff); return; }
    writeW(a, (v >>> 16) & 0xffff); writeW(a + 2, v & 0xffff);
  };

  const cpu = new Cpu68k(readB, readW, readL, writeB, writeW, writeL);
  cpu.reset();
  assert.equal(cpu.a[7], 0x00fffe00, "68000 initial SP");
  assert.equal(cpu.pc, 0x00000200, "68000 Reset PC");

  const runUntilVBlank = () => {
    const startVB = vblankReads;
    for (let s = 0; s < 50000; s++) {
      cpu.step();
      if (vblankReads >= startVB + 4) return;
    }
    throw new Error("Genesis 68000 loop did not hit VBlank");
  };

  // Run init + 30 VBlanks
  for (let s = 0; s < 30000 && vblankReads === 0; s++) cpu.step();
  assert.equal(tmss, 0x53454741, "Genesis TMSS must write 'SEGA' to $A14000");
  assert.equal(z80Bus, 0x0100, "Genesis must request Z80 bus $A11100=$0100");
  assert.equal(z80Reset, 0x0100, "Genesis must release Z80 reset $A11200=$0100");
  assert.equal(vdpRegs.length, 19, `Genesis must write 19 VDP regs (got ${vdpRegs.length})`);
  assert.ok(cram.subarray(0, 8).some((b) => b !== 0), "Genesis CRAM palette loaded");
  assert.ok(vram.subarray(0x0020, 0x0020 + 2048).some((b) => b !== 0), "Genesis 2048-byte VRAM font must contain glyph data");

  // Plane A text at $C104 (64-col aligned, 2 bytes/cell, tileIdx = ASCII - 0x20 + 1)
  let planeTxt = "";
  for (let i = 0; i < 64; i++) {
    const tile = (vram[0xc104 + i * 2] << 8) | vram[0xc104 + i * 2 + 1];
    planeTxt += tile > 0 ? String.fromCharCode((tile - 1 + 0x20) & 0x7f) : " ";
  }
  assert.ok(planeTxt.includes("LSDJ-MD"), `Genesis Plane A missing LSDJ-MD header: "${planeTxt}"`);

  ymWrites.length = 0;
  psgWrites.length = 0;
  for (let f = 0; f < 30; f++) runUntilVBlank();
  assert.ok(ymWrites.length > 20, `Genesis 30 VBlanks must drive YM2612 $A04000-$A04003 (got ${ymWrites.length})`);
  assert.ok(psgWrites.length > 10, `Genesis 30 VBlanks must drive SN76489 PSG $C00011 (got ${psgWrites.length})`);

  // Test Genesis interactive TH=1 editor: Down -> cursor=1, Right -> TL brightness +2 ($40), B -> mute & Key-Off ($28)
  ymWrites.length = 0;
  pad1HiMask = 0x02; // Down
  runUntilVBlank();
  assert.equal(ram[0x0000], 1, `Genesis Down must move cursor to 1 (got ${ram[0x0000]})`);
  pad1HiMask = 0x08; // Right
  runUntilVBlank();
  assert.equal(ram[0x0002], 0x12, `Genesis Right must step FM TL offset to 0x12 (got 0x${ram[0x0002].toString(16)})`);
  assert.ok(ymWrites.some(([a, v]) => a === 0xa04000 && v === 0x40), "Genesis Right must write YM2612 OP1 TL reg $40");
  pad1HiMask = 0x10; // B -> mute CH1 + Key-Off $28
  runUntilVBlank();
  assert.equal(ram[0x0001] & 0x02, 0, "Genesis B must mute CH1 bit in $FF0001");
  assert.ok(ymWrites.some(([a, v]) => a === 0xa04000 && v === 0x28), "Genesis B must emit YM2612 Key-Off reg $28");
  pad1HiMask = 0x00;

  // Inject Pad 1 A press -> PSG silence [0x9F, 0xBF, 0xDF, 0xFF] and paused!
  psgWrites.length = 0;
  pad1PressA = true;
  runUntilVBlank();
  const tail = psgWrites.slice(-4);
  assert.deepEqual(tail, [0x9f, 0xbf, 0xdf, 0xff], `Genesis Pad 1 A must silence PSG (got ${tail.map((x) => "0x" + x.toString(16))})`);
  pad1PressA = false;
  ymWrites.length = 0;
  psgWrites.length = 0;
  runUntilVBlank();
  assert.equal(ymWrites.length, 0, "Genesis paused VBlank must emit zero YM2612 writes");
  assert.equal(psgWrites.length, 0, "Genesis paused VBlank must emit zero PSG writes");

  console.log(`[rom-boot] Genesis .md PASS (TMSS=SEGA, 19 VDP regs, font + Plane A ok, 30-VBlank YM2612+PSG ok, Pad A pause ok)`);
}

verifyNesBoot();
verifySidPrgBoot();
verifySmsBoot();
verifyGenesisBoot();
console.log("[rom-boot] ALL 4 INTERACTIVE HARDWARE ROM BOOT GATES PASSED!");
