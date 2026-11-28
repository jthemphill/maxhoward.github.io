# boop. trainer

Unofficial fan project. Not affiliated with or endorsed by Smirk & Dagger Games; boop. is their trademark.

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
