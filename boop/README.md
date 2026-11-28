# boop.tool

Unofficial fan project. Not affiliated with or endorsed by Smirk & Dagger Games; boop. is their trademark.

## Boop Zero opponent

In Play, choose **Gray plays → Fixed level → Boop Zero (neural)**. This unrated opponent uses a small policy/value network trained on 128 self-play games and searches 8,192 simulations per move. The C++ engine runs on the CPU in a Web Worker. The worker, WebAssembly module and checkpoint load on Gray’s first Boop Zero turn. Play once online to cache them for offline games.

Run `node --test zero/test.mjs` from this folder to test the shipped worker and checkpoint. To rebuild the included module on Ubuntu 24.04, install `clang-18`, `lld-18`, `wasi-libc`, `libc++-18-dev-wasm32`, `libc++abi-18-dev-wasm32` and `libclang-rt-18-dev-wasm32`, then run the following command.

```sh
clang++-18 --target=wasm32-wasi --sysroot=/usr -stdlib=libc++ \
  -isystem /usr/lib/llvm-18/include/wasm32-wasi/c++/v1 -L/usr/lib/llvm-18/lib/wasm32-wasi \
  -mexec-model=reactor -std=c++20 -O3 -flto -fno-exceptions -ffp-contract=off \
  -DNDEBUG -Wl,--strip-all zero/src/wasm-player.cpp -o zero/boop-player.wasm
```

## Hosting on GitHub Pages
1. Put every file in this folder at the root of a repository (keep the `icons` folder).
2. Repository Settings → Pages → Deploy from a branch → `main` / root.
3. Open the Pages URL on a phone and choose "Install app" or "Add to Home screen".

## Updating
Replace `index.html`, then change `VERSION` in `sw.js` to match the new app version (e.g. `boop-1.2`) so installed copies drop the old cache.
Installed copies pick up the new version the next time they're opened online (sometimes on the second launch).

## Version and feedback
The footer shows the version (`APP_VERSION` in index.html) and a "Send feedback on GitHub" link.
On a `USERNAME.github.io` address the link opens a new issue in `USERNAME/USERNAME.github.io`, pre-filled with the version, tab and device.
To send feedback elsewhere, set `FEEDBACK_REPO` (e.g. `'owner/repo'`) in index.html. Issues must be enabled on that repo.
Versions are major.minor: stay on 1.x until an update is a big departure, then go to 2.0.
When you release a change, bump `APP_VERSION` in index.html (e.g. `1.1` → `1.2`) and set `VERSION` in sw.js to match (`boop-1.2`).
