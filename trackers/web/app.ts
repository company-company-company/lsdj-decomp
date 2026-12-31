// A minimal host for the tracker. Chiptunes.app supplies playback through its own
// emulators, which are not part of this repository, so this page edits, adapts and exports.
import { NativeTrackerStudio } from "./native-tracker-ui";

const root = document.getElementById("native-tracker-root")!;

new NativeTrackerStudio(root, {
  onDownload(bytes, title, ext) {
    const url = URL.createObjectURL(new Blob([bytes as BlobPart]));
    const link = document.createElement("a");
    link.href = url;
    link.download = `${title.trim().replace(/[^\w-]+/g, "-").toLowerCase() || "song"}.${ext}`;
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  },
  async onPlayHardware() {
    throw new Error("this page has no emulators. Export the song and open it in one, or use chiptunes.app.");
  },
  onStopHardware() {},
});
