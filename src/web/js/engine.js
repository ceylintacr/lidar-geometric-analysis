// C++ motorunu (lidar.wasm) yükler ve tek bir analyze() fonksiyonu sunar.

export async function loadEngine() {
  // motor hiçbir şey yazdırmaz; standart kütüphane bu üç fonksiyonun var olmasını ister
  const unused = () => 8;
  const wasi = { fd_write: unused, fd_seek: unused, fd_close: unused };
  const response = await fetch("lidar.wasm");
  const { instance } = await WebAssembly.instantiate(await response.arrayBuffer(), { wasi_snapshot_preview1: wasi });
  const engine = instance.exports;
  engine._initialize();

  return (toml, settings) => {
    const text = new TextEncoder().encode(toml.replaceAll("\0", " ") + "\0");
    const input = engine.allocate(text.length);
    new Uint8Array(engine.memory.buffer).set(text, input);
    const output = engine.analyze(input, settings.tolerance, settings.maxGap, settings.minPoints, settings.minAngle);
    engine.release(input);

    const memory = new Uint8Array(engine.memory.buffer);
    return JSON.parse(new TextDecoder().decode(memory.subarray(output, memory.indexOf(0, output))));
  };
}
