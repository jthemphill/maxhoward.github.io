// Keep one instance for the current game so subsequent turns reuse its heap.
let engine;
const simulations = 8192;

async function loadEngine() {
  const [module, model] = await Promise.all([fetch('boop-player.wasm'), fetch('boop.model')]);
  if (!module.ok || !model.ok) throw new Error('Could not load the engine');
  const [{instance}, text] = await Promise.all([
    module.arrayBuffer().then(bytes => WebAssembly.instantiate(bytes)),
    model.text()
  ]);
  const [version, ...fields] = text.trim().split(/\s+/);
  const weights = Float32Array.from(fields, Number);
  if (version !== 'boop-zero-v1' || weights.length !== 152 || !weights.every(Number.isFinite)) {
    throw new Error('Invalid checkpoint');
  }
  const api = instance.exports;
  api._initialize();
  new Float32Array(api.memory.buffer, api.weight_data(), weights.length).set(weights);
  return api;
}

self.onmessage = async ({data: state}) => {
  try {
    const api = await (engine ??= loadEngine());
    // Searching may grow the heap. Refresh the board view before every turn.
    new Int8Array(api.memory.buffer, api.board_data(), 36).set(state.b);
    const code = api.choose_move(state.turn, state.pool[0][1], state.pool[1][1], simulations);
    if (code < 0) throw new Error('Invalid position');
    const cells = [];
    // Each graduation square is stored as a one-based index in six bits.
    for (let rest = code >>> 7; rest; rest >>>= 6) cells.push((rest & 63) - 1);
    self.postMessage({cell: code & 63, cat: !!(code & 64), cells});
  } catch (error) {
    self.postMessage({error: error.message});
  }
};
