# Dynamic lighting

Based on upstream 44891b2. Enable **Dynamic lighting** in **Mods → Super Metroid Map and HUD** after building. The switch defaults to off.

For a Git checkout at that revision, apply the standalone patch with
`git apply dynamic-lighting.patch` and run `git submodule update --init --recursive`.
The modified ZIP already includes the patch. Like the upstream ZIP it excludes submodule contents. Use the framework revisions in framework_pins.txt and follow the upstream build guide. Supply your own ROM locally.

The presentation overlay uses a warm suit light and colored projectile lights, with a wider radius for charged shots. It preserves black pixels and skips the top 32 rows. The screen-space effect can cross walls. Projectile positions are sampled from the displayed snapshot when available.

Run the sm_dynamic_lighting CTest for synthetic frame checks. For a gameplay check, compare the same room with the switch on and off, fire near both screen edges, then pause and enter a doorway.

## Ambient lighting

Under Dynamic lighting, select **Atmospheric** for area-specific color, deeper shadows near the bottom of the screen and reflected light around water, lava and acid. **Deep** doubles the ambient adjustment. **Classic** restores the previous suit and projectile lighting. All three modes keep the HUD clear. Liquid reflections follow the surface height across the frame and may extend through solid tiles.

On Windows 11, close the game and run the latest Build-Windows.bat from an extracted ZIP. The helper updates a clean main checkout in D:\SMRecomp\source by fast-forwarding and reuses the build cache. Keep the extracted ZIP separate from the source checkout.
