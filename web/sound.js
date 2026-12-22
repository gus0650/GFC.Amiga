/* Plays the blocks of sound the page sends: 1024 samples left, then 1024 right.
   Asks for the next block when one is used up. */
const BLOCK = 1024;

class AmigaSound extends AudioWorkletProcessor {
  constructor() {
    super();
    this.blocks = [];
    this.pos = 0;
    this.asked = 0;
    this.port.onmessage = m => { this.blocks.push(m.data); };
  }

  process(inputs, [[left, right]]) {
    if (this.blocks.length < 4 && --this.asked <= 0) {
      this.asked = 4;                       // ask at most every 4th call
      this.port.postMessage('more');
    }
    const block = this.blocks[0];
    if (block) {
      left.set(block.subarray(this.pos, this.pos + left.length));
      right.set(block.subarray(BLOCK + this.pos, BLOCK + this.pos + right.length));
      this.pos += left.length;
      if (this.pos >= BLOCK) { this.pos = 0; this.blocks.shift(); }
    }
    return true;
  }
}
registerProcessor('amiga-sound', AmigaSound);
