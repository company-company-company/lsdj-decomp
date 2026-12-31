// Minimal Label-Resolving Macro Assemblers for MOS 6502, Zilog Z80, and Motorola 68000.
// Used by LSDj-NES, LSDj-SID, LSDj-SMS, and LSDj-MD to emit genuine, zero-offset-bug
// native CPU bytecode sequencer engines directly into .nes/.nsf, .sid, .sms, and .md binaries.

// ---------------------------------------------------------------------------
// 1. MOS 6502 Assembler (for NES 2A03 .nsf/.nes and C64 SID .sid)
// ---------------------------------------------------------------------------
export class Asm6502 {
  constructor(origin = 0x8000) {
    this.origin = origin;
    this.bytes = [];
    this.labels = new Map();
    this.fixups = [];
  }
  pc() { return this.origin + this.bytes.length; }
  label(name) { this.labels.set(name, this.pc()); return this; }
  emit(...vals) { for (const v of vals) this.bytes.push(v & 0xff); return this; }
  word(v) {
    if (typeof v === "string") {
      this.fixups.push({ type: "abs16", pos: this.bytes.length, target: v });
      this.emit(0, 0);
    } else {
      this.emit(v & 0xff, (v >> 8) & 0xff);
    }
    return this;
  }
  lo(name) { this.fixups.push({ type: "lo8", pos: this.bytes.length, target: name }); this.emit(0); return this; }
  hi(name) { this.fixups.push({ type: "hi8", pos: this.bytes.length, target: name }); this.emit(0); return this; }
  rel(name) { this.fixups.push({ type: "rel8", pos: this.bytes.length, target: name, basePc: this.pc() + 1 }); this.emit(0); return this; }

  // Loads / Stores / Transfers
  ldaImm(v) { return typeof v === "string" ? this.emit(0xa9).lo(v) : this.emit(0xa9, v); }
  ldaImmLo(name) { return this.emit(0xa9).lo(name); }
  ldaImmHi(name) { return this.emit(0xa9).hi(name); }
  ldaZp(z) { return this.emit(0xa5, z); }
  ldaZpX(z) { return this.emit(0xb5, z); }
  ldaAbs(a) { return this.emit(0xad).word(a); }
  ldaAbsX(a) { return this.emit(0xbd).word(a); }
  ldaAbsY(a) { return this.emit(0xb9).word(a); }
  ldaIndY(z) { return this.emit(0xb1, z); }

  ldxImm(v) { return this.emit(0xa2, v); }
  ldxZp(z) { return this.emit(0xa6, z); }
  ldxAbs(a) { return this.emit(0xae).word(a); }
  ldxAbsY(a) { return this.emit(0xbe).word(a); }

  ldyImm(v) { return this.emit(0xa0, v); }
  ldyZp(z) { return this.emit(0xa4, z); }
  ldyAbs(a) { return this.emit(0xac).word(a); }
  ldyAbsX(a) { return this.emit(0xbc).word(a); }

  staZp(z) { return this.emit(0x85, z); }
  staZpX(z) { return this.emit(0x95, z); }
  staAbs(a) { return this.emit(0x8d).word(a); }
  staAbsX(a) { return this.emit(0x9d).word(a); }
  staAbsY(a) { return this.emit(0x99).word(a); }
  stxZp(z) { return this.emit(0x86, z); }
  stxAbs(a) { return this.emit(0x8e).word(a); }
  styZp(z) { return this.emit(0x84, z); }
  styAbs(a) { return this.emit(0x8c).word(a); }

  tax() { return this.emit(0xaa); }
  txa() { return this.emit(0x8a); }
  tay() { return this.emit(0xa8); }
  tya() { return this.emit(0x98); }
  inx() { return this.emit(0xe8); }
  dex() { return this.emit(0xca); }
  iny() { return this.emit(0xc8); }
  dey() { return this.emit(0x88); }
  incZp(z) { return this.emit(0xe6, z); }
  incZpX(z) { return this.emit(0xf6, z); }
  decZp(z) { return this.emit(0xc6, z); }
  decZpX(z) { return this.emit(0xd6, z); }

  // ALU / Logic / Shifts
  clc() { return this.emit(0x18); }
  sec() { return this.emit(0x38); }
  adcImm(v) { return this.emit(0x69, v); }
  adcZp(z) { return this.emit(0x65, z); }
  adcZpX(z) { return this.emit(0x75, z); }
  adcAbs(a) { return this.emit(0x6d).word(a); }
  sbcImm(v) { return this.emit(0xe9, v); }
  sbcZp(z) { return this.emit(0xe5, z); }
  andImm(v) { return this.emit(0x29, v); }
  oraImm(v) { return this.emit(0x09, v); }
  oraZp(z) { return this.emit(0x05, z); }
  aslA() { return this.emit(0x0a); }
  lsrA() { return this.emit(0x4a); }
  cmpImm(v) { return this.emit(0xc9, v); }
  cmpZp(z) { return this.emit(0xc5, z); }
  cmpAbs(a) { return this.emit(0xcd).word(a); }
  cpxImm(v) { return this.emit(0xe0, v); }
  cpyImm(v) { return this.emit(0xc0, v); }

  // Branches & Flow
  beq(name) { return this.emit(0xf0).rel(name); }
  bne(name) { return this.emit(0xd0).rel(name); }
  bcs(name) { return this.emit(0xb0).rel(name); }
  bcc(name) { return this.emit(0x90).rel(name); }
  bmi(name) { return this.emit(0x30).rel(name); }
  bpl(name) { return this.emit(0x10).rel(name); }
  jmp(a) { return this.emit(0x4c).word(a); }
  jsr(a) { return this.emit(0x20).word(a); }
  rts() { return this.emit(0x60); }
  pha() { return this.emit(0x48); }
  pla() { return this.emit(0x68); }
  nop() { return this.emit(0xea); }

  data(arr) { for (let i = 0; i < arr.length; i++) this.bytes.push(arr[i] & 0xff); return this; }

  assemble() {
    const out = Uint8Array.from(this.bytes);
    for (const fx of this.fixups) {
      const addr = this.labels.get(fx.target);
      if (addr === undefined) throw new Error(`Asm6502 unresolved label: ${fx.target}`);
      if (fx.type === "abs16") {
        out[fx.pos] = addr & 0xff;
        out[fx.pos + 1] = (addr >> 8) & 0xff;
      } else if (fx.type === "lo8") {
        out[fx.pos] = addr & 0xff;
      } else if (fx.type === "hi8") {
        out[fx.pos] = (addr >> 8) & 0xff;
      } else if (fx.type === "rel8") {
        const diff = addr - fx.basePc;
        if (diff < -128 || diff > 127) {
          throw new Error(`Asm6502 branch out of range to ${fx.target}: ${diff}`);
        }
        out[fx.pos] = diff & 0xff;
      }
    }
    return { bytes: out, labels: this.labels };
  }
}

// ---------------------------------------------------------------------------
// 2. Zilog Z80 Assembler (for Sega Master System .sms)
// ---------------------------------------------------------------------------
export class AsmZ80 {
  constructor(origin = 0x0000) {
    this.origin = origin;
    this.bytes = [];
    this.labels = new Map();
    this.fixups = [];
  }
  pc() { return this.origin + this.bytes.length; }
  label(name) { this.labels.set(name, this.pc()); return this; }
  emit(...vals) { for (const v of vals) this.bytes.push(v & 0xff); return this; }
  word(v) {
    if (typeof v === "string") {
      this.fixups.push({ type: "abs16", pos: this.bytes.length, target: v });
      this.emit(0, 0);
    } else {
      this.emit(v & 0xff, (v >> 8) & 0xff);
    }
    return this;
  }
  rel(name) { this.fixups.push({ type: "rel8", pos: this.bytes.length, target: name, basePc: this.pc() + 1 }); this.emit(0); return this; }

  di() { return this.emit(0xf3); }
  ei() { return this.emit(0xfb); }
  im1() { return this.emit(0xed, 0x56); }
  halt() { return this.emit(0x76); }
  nop() { return this.emit(0x00); }
  ret() { return this.emit(0xc9); }
  reti() { return this.emit(0xed, 0x4d); }
  pushAF() { return this.emit(0xf5); }
  popAF() { return this.emit(0xf1); }
  pushBC() { return this.emit(0xc5); }
  popBC() { return this.emit(0xc1); }
  pushDE() { return this.emit(0xd5); }
  popDE() { return this.emit(0xd1); }
  pushHL() { return this.emit(0xe5); }
  popHL() { return this.emit(0xe1); }

  ldSp(v) { return this.emit(0x31).word(v); }
  ldA(v) { return this.emit(0x3e, v); }
  ldB(v) { return this.emit(0x06, v); }
  ldC(v) { return this.emit(0x0e, v); }
  ldD(v) { return this.emit(0x16, v); }
  ldE(v) { return this.emit(0x1e, v); }
  ldH(v) { return this.emit(0x26, v); }
  ldL(v) { return this.emit(0x2e, v); }
  ldBC(v) { return this.emit(0x01).word(v); }
  ldDE(v) { return this.emit(0x11).word(v); }
  ldHL(v) { return this.emit(0x21).word(v); }
  ldAFromMem(a) { return this.emit(0x3a).word(a); }
  ldMemFromA(a) { return this.emit(0x32).word(a); }
  ldAFromHL() { return this.emit(0x7e); }
  ldAFromDE() { return this.emit(0x1a); }
  ldHLFromA() { return this.emit(0x77); }
  ldBFromA() { return this.emit(0x47); }
  ldCFromA() { return this.emit(0x4f); }
  ldDFromA() { return this.emit(0x57); }
  ldEFromA() { return this.emit(0x5f); }
  ldAFromB() { return this.emit(0x78); }
  ldAFromC() { return this.emit(0x79); }
  ldAFromD() { return this.emit(0x7a); }
  ldAFromE() { return this.emit(0x7b); }
  ldAFromH() { return this.emit(0x7c); }
  ldAFromL() { return this.emit(0x7d); }
  ldLFromA() { return this.emit(0x6f); }
  ldHFromA() { return this.emit(0x67); }
  ldEFromHL() { return this.emit(0x5e); }
  ldDFromHL() { return this.emit(0x56); }
  ldCFromHL() { return this.emit(0x4e); }
  ldBFromHL() { return this.emit(0x46); }
  exDEHL() { return this.emit(0xeb); }

  incA() { return this.emit(0x3c); }
  decA() { return this.emit(0x3d); }
  incB() { return this.emit(0x04); }
  decB() { return this.emit(0x05); }
  incHL() { return this.emit(0x23); }
  incDE() { return this.emit(0x13); }
  addHLDE() { return this.emit(0x19); }
  addHLBC() { return this.emit(0x09); }
  addHLHL() { return this.emit(0x29); }
  addA(v) { return this.emit(0xc6, v); }
  addAB() { return this.emit(0x80); }
  addAC() { return this.emit(0x81); }
  addAD() { return this.emit(0x82); }
  addAE() { return this.emit(0x83); }
  subA(v) { return this.emit(0xd6, v); }
  andA(v) { return this.emit(0xe6, v); }
  orA(v) { return this.emit(0xf6, v); }
  orAA() { return this.emit(0xb7); }
  xorA() { return this.emit(0xaf); }
  cpA(v) { return this.emit(0xfe, v); }
  cpB() { return this.emit(0xb8); }
  rrca() { return this.emit(0x0f); }
  srlA() { return this.emit(0xcb, 0x3f); }
  slaA() { return this.emit(0xcb, 0x27); }

  outImm(port) { return this.emit(0xd3, port); }
  inImm(port) { return this.emit(0xdb, port); }

  jp(a) { return this.emit(0xc3).word(a); }
  jpZ(a) { return this.emit(0xca).word(a); }
  jpNZ(a) { return this.emit(0xc2).word(a); }
  jpC(a) { return this.emit(0xda).word(a); }
  jpNC(a) { return this.emit(0xd2).word(a); }
  jr(name) { return this.emit(0x18).rel(name); }
  jrZ(name) { return this.emit(0x28).rel(name); }
  jrNZ(name) { return this.emit(0x20).rel(name); }
  jrC(name) { return this.emit(0x38).rel(name); }
  jrNC(name) { return this.emit(0x30).rel(name); }
  djnz(name) { return this.emit(0x10).rel(name); }
  call(a) { return this.emit(0xcd).word(a); }

  padTo(addr, fill = 0x00) {
    while (this.pc() < addr) this.bytes.push(fill & 0xff);
    return this;
  }
  data(arr) { for (let i = 0; i < arr.length; i++) this.bytes.push(arr[i] & 0xff); return this; }

  assemble() {
    const out = Uint8Array.from(this.bytes);
    for (const fx of this.fixups) {
      const addr = this.labels.get(fx.target);
      if (addr === undefined) throw new Error(`AsmZ80 unresolved label: ${fx.target}`);
      if (fx.type === "abs16") {
        out[fx.pos] = addr & 0xff;
        out[fx.pos + 1] = (addr >> 8) & 0xff;
      } else if (fx.type === "rel8") {
        const diff = addr - fx.basePc;
        if (diff < -128 || diff > 127) {
          throw new Error(`AsmZ80 branch out of range to ${fx.target}: ${diff}`);
        }
        out[fx.pos] = diff & 0xff;
      }
    }
    return { bytes: out, labels: this.labels };
  }
}

// ---------------------------------------------------------------------------
// 3. Motorola 68000 Assembler (for Sega Genesis / Mega Drive .md)
// ---------------------------------------------------------------------------
export class Asm68k {
  constructor(origin = 0x000200) {
    this.origin = origin;
    this.bytes = [];
    this.labels = new Map();
    this.fixups = [];
  }
  pc() { return this.origin + this.bytes.length; }
  align2() { if (this.bytes.length & 1) this.bytes.push(0); return this; }
  label(name) { this.align2(); this.labels.set(name, this.pc()); return this; }
  w16(v) { this.bytes.push((v >> 8) & 0xff, v & 0xff); return this; }
  w32(v) {
    if (typeof v === "string") {
      this.fixups.push({ type: "abs32", pos: this.bytes.length, target: v });
      this.bytes.push(0, 0, 0, 0);
    } else {
      this.bytes.push((v >>> 24) & 0xff, (v >>> 16) & 0xff, (v >>> 8) & 0xff, v & 0xff);
    }
    return this;
  }
  rel16(name) {
    this.fixups.push({ type: "rel16", pos: this.bytes.length, target: name, basePc: this.pc() });
    this.w16(0);
    return this;
  }

  // Core 68000 opcodes (big-endian)
  nop() { return this.w16(0x4e71); }
  rts() { return this.w16(0x4e75); }
  moveSrImm(v) { return this.w16(0x46fc).w16(v); }
  moveq(imm8, dn) { return this.w16(0x7000 | ((dn & 7) << 9) | (imm8 & 0xff)); }
  moveImmLToDn(val, dn) { return this.w16(0x203c | ((dn & 7) << 9)).w32(val); }
  moveImmWToDn(val, dn) { return this.w16(0x303c | ((dn & 7) << 9)).w16(val); }
  moveImmBToAbsL(val, addr) { return this.w16(0x13fc).w16(val & 0xff).w32(addr); }
  moveImmWToAbsL(val, addr) { return this.w16(0x33fc).w16(val).w32(addr); }
  moveImmLToAbsL(val, addr) { return this.w16(0x23fc).w32(val).w32(addr); }
  leaAbsL(addr, an) { return this.w16(0x41f9 | ((an & 7) << 9)).w32(addr); }
  moveBPostIncToDn(an, dn) { return this.w16(0x1018 | ((dn & 7) << 9) | (an & 7)); }
  moveWPostIncToDn(an, dn) { return this.w16(0x3018 | ((dn & 7) << 9) | (an & 7)); }
  moveBIndToDn(an, dn) { return this.w16(0x1010 | ((dn & 7) << 9) | (an & 7)); }
  moveBDnToInd(dn, an) { return this.w16(0x1080 | ((an & 7) << 9) | (dn & 7)); }
  moveBDnToDisp(dn, an, disp16) { return this.w16(0x1140 | ((an & 7) << 9) | (dn & 7)).w16(disp16 & 0xffff); }
  moveBDnToAbsL(dn, addr) { return this.w16(0x13c0 | (dn & 7)).w32(addr); }
  moveBDispToDn(an, disp16, dn) { return this.w16(0x1028 | ((dn & 7) << 9) | (an & 7)).w16(disp16 & 0xffff); }
  moveBImmToInd(val, an) { return this.w16(0x10bc | ((an & 7) << 9)).w16(val & 0xff); }
  moveBImmToDisp(val, an, disp16) { return this.w16(0x117c | ((an & 7) << 9)).w16(val & 0xff).w16(disp16 & 0xffff); }
  moveBAbsLToDn(addr, dn) { return this.w16(0x1039 | ((dn & 7) << 9)).w32(addr); }
  moveWIndToDn(an, dn) { return this.w16(0x3010 | ((dn & 7) << 9) | (an & 7)); }
  moveWAnIdxToDn(an, idxDn, dn) { return this.w16(0x3030 | ((dn & 7) << 9) | (an & 7)).w16(((idxDn & 7) << 12) | 0x0000); }
  moveBAnIdxToDn(an, idxDn, dn) { return this.w16(0x1030 | ((dn & 7) << 9) | (an & 7)).w16(((idxDn & 7) << 12) | 0x0000); }
  moveDnToDnW(src, dst) { return this.w16(0x3000 | ((dst & 7) << 9) | (src & 7)); }
  moveDnToDnL(src, dst) { return this.w16(0x2000 | ((dst & 7) << 9) | (src & 7)); }

  addqW(imm, dn) { return this.w16(0x5040 | (((imm & 7) & 7) << 9) | (dn & 7)); }
  addqL(imm, an) { return this.w16(0x5088 | (((imm & 7) & 7) << 9) | (an & 7)); }
  addWDnToDn(src, dst) { return this.w16(0xd040 | ((dst & 7) << 9) | (src & 7)); }
  addImmWDn(val, dn) { return this.w16(0x0640 | (dn & 7)).w16(val & 0xffff); }
  addADnWToAn(dn, an) { return this.w16(0xd0c0 | ((an & 7) << 9) | (dn & 7)); }
  andImmWDn(val, dn) { return this.w16(0x0240 | (dn & 7)).w16(val & 0xffff); }
  orImmBDn(val, dn) { return this.w16(0x0000 | (dn & 7)).w16(val & 0xff); }
  lslW(cnt, dn) { return this.w16(0xe148 | (((cnt & 7) & 7) << 9) | (dn & 7)); }
  lsrW(cnt, dn) { return this.w16(0xe048 | (((cnt & 7) & 7) << 9) | (dn & 7)); }
  cmpImmBDn(val, dn) { return this.w16(0x0c00 | (dn & 7)).w16(val & 0xff); }
  cmpImmWDn(val, dn) { return this.w16(0x0c40 | (dn & 7)).w16(val & 0xffff); }
  tstBDn(dn) { return this.w16(0x4a00 | (dn & 7)); }
  btstImmInd(bit, an) { return this.w16(0x0810 | (an & 7)).w16(bit & 7); }
  btstImmDn(bit, dn) { return this.w16(0x0800 | (dn & 7)).w16(bit & 15); }

  bra(name) { return this.w16(0x6000).rel16(name); }
  bsr(name) { return this.w16(0x6100).rel16(name); }
  beq(name) { return this.w16(0x6700).rel16(name); }
  bne(name) { return this.w16(0x6600).rel16(name); }
  blt(name) { return this.w16(0x6d00).rel16(name); }
  bge(name) { return this.w16(0x6c00).rel16(name); }
  dbra(dn, name) { return this.w16(0x51c8 | (dn & 7)).rel16(name); }

  data(arr) { for (let i = 0; i < arr.length; i++) this.bytes.push(arr[i] & 0xff); return this; }

  assemble() {
    this.align2();
    const out = Uint8Array.from(this.bytes);
    for (const fx of this.fixups) {
      const addr = this.labels.get(fx.target);
      if (addr === undefined) throw new Error(`Asm68k unresolved label: ${fx.target}`);
      if (fx.type === "abs32") {
        out[fx.pos] = (addr >>> 24) & 0xff;
        out[fx.pos + 1] = (addr >>> 16) & 0xff;
        out[fx.pos + 2] = (addr >>> 8) & 0xff;
        out[fx.pos + 3] = addr & 0xff;
      } else if (fx.type === "rel16") {
        const diff = addr - fx.basePc;
        if (diff < -32768 || diff > 32767) {
          throw new Error(`Asm68k branch out of range to ${fx.target}: ${diff}`);
        }
        out[fx.pos] = (diff >> 8) & 0xff;
        out[fx.pos + 1] = diff & 0xff;
      }
    }
    return { bytes: out, labels: this.labels };
  }
}
