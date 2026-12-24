# Comic Archives

In this specification, a comic book archive is a directly opened local CBZ, CBT, CB7, or CBR archive.

## Two-Page Spread and Reading Direction

When the active navigation scope is a comic book archive, `S` toggles Two-Page Spread.

Two-Page Spread displays the current page and the next page when both pages are eligible images. Their left/right placement follows the active reading direction.

The first archive page is treated as a cover and is always displayed alone.

Any page whose pixel width is greater than its pixel height is treated as a wide page and is displayed alone.

If the next page after the current page is wide, the current page is displayed alone and the next navigation action opens that wide page.

If the next opened collection item after the current image is a video, the current image is displayed alone and the next navigation action opens that item according to the collection-video behavior in [File Access](file-access.md#opened-collections).

Two-Page Spread is unavailable for ordinary image files, direct video files, KDE-supported archive URLs, directly opened non-comic archives, and directly opened directories.

Showing a disabled Two-Page Spread toolbar control while a non-comic archive or directory collection is active does not make Two-Page Spread available.

When the active navigation scope is a comic book archive, `B` toggles Right-to-Left Reading mode.

Right-to-Left Reading mode is off by default, is unavailable for ordinary image files, direct video files, KDE-supported archive URLs, directly opened non-comic archives, and directly opened directories, and is not saved as a global setting.

Showing a disabled Right-to-Left Reading toolbar control while a non-comic archive or directory collection is active does not make Right-to-Left Reading available.

Moving to a sibling comic book archive with Previous Archive or Next Archive preserves the current Right-to-Left Reading mode state.

When Two-Page Spread shows two pages, zooming and panning operate on the combined two-page spread as one virtual image.

Fit, Fit Height, Fit Width, manual zoom, scrollbars, drag panning, wheel zoom, keyboard panning, and scan shortcuts use the full spread bounds.

The spread has no added page gap.

The page number, window title, archive navigation position, and one-page movement start from the primary/current page. Deletion remains the collection-level operation defined by [File Access](file-access.md#deletion) and does not target an internal spread page.

In Left-to-Right Reading mode, the primary/current page is rendered on the left and the next page is rendered on the right.

In Right-to-Left Reading mode, the primary/current page is rendered on the right and the next page is rendered on the left.

When navigation in Two-Page Spread targets another eligible two-page spread, KiriView accepts the target while keeping the previous complete page or spread visible as a non-interactive fallback. It never presents only one page of the target spread.

The target spread appears only after both pages are ready.

If the target page is the cover, wide, last page, or cannot be paired with an eligible next page, KiriView displays the target page alone once that page is ready.

While a Two-Page Spread navigation transition is loading, the previously displayed complete page or spread remains the last committed image presentation until the complete target is ready. KiriView must not expose a partially prepared target spread as the active image presentation.

If a Two-Page Spread navigation replacement fails, KiriView discards the fallback and shows the selected target's error state instead of restoring the previous presentation.

If switching between single-page and Two-Page Spread display cannot complete, KiriView keeps the requested display mode selected and shows the target's error state instead of restoring the previous presentation.

## Two-Page Spread Navigation

When Two-Page Spread is enabled for a directly opened comic book archive, ordinary Previous and Next page navigation move by the currently displayed spread rather than always by one page.

If two pages are visible, Next opens the first page after the displayed spread in reading order.

If only one page is visible, Next opens the next page.

Previous opens the previous eligible spread in reading order, falling back to the immediately previous page in that order when that page is the cover or a wide page.

Shift+Left and Shift+Right are fixed viewer-only shortcuts for moving by exactly one page while an image is ready.

Their direction is physical: in Left-to-Right Reading mode, Shift+Left opens the previous page and Shift+Right opens the next page; in Right-to-Left Reading mode, Shift+Left opens the next page and Shift+Right opens the previous page.

These fixed shortcuts are inactive while the page number or zoom input is focused or Keyboard Shortcuts help is open, and are not user-configurable actions.

When a Two-Page Spread navigation target is loading and the supported media list is known, additional Previous, Next, Shift+Left, or Shift+Right navigation is calculated from the most recent requested primary page.

KiriView moves by one primary page selection at a time while loading. The final single-page or two-page spread pairing is decided after the selected primary page has loaded.

## Archive Navigation

Archive navigation considers only comic book archives.

The current archive can be the comic book archive whose image is displayed, or an empty sibling comic book archive reached through archive navigation.

When the current media item is inside a local comic book archive opened directly by KiriView, its archive is that archive file.

The Previous Archive and Next Archive actions open the previous or next sibling comic book archive beside the current archive.

When the current item is a normal image file, direct video file, inside a KDE-supported archive URL, or inside a directly opened non-comic archive collection, the Previous Archive and Next Archive actions are disabled.

Previous Archive and Next Archive are also disabled inside directly opened directory collections.

Sibling archive candidates are comic book archives in the current archive's parent directory.

Candidates are sorted with the same user locale-aware file name order used for image navigation.

If sibling archive discovery fails or its complete parent-directory result exceeds KiriView's safe sibling-discovery limits, KiriView keeps the current archive unchanged and does not navigate using a partial candidate list. A later Previous Archive or Next Archive request retries discovery.

Navigation does not wrap. Pressing Previous Archive on the first candidate keeps the current view unchanged and shows `No previous collection`; pressing Next Archive on the last candidate keeps the current view unchanged and shows `No next collection`.

`[` opens the previous sibling archive and `]` opens the next sibling archive when archive navigation is available.

`Home` opens the first supported media item in the current archive, and `End` opens the last supported media item in the current archive.

Opening a sibling comic book archive follows the first-item and collection-video behavior in [File Access](file-access.md#opened-collections), using the same supported-media ordering as page navigation.

When KiriView is started with a direct comic book archive source, the first supported media item appears in the main viewport once it is display-ready or represented by an unsupported-video placeholder. Thumbnail Panel visibility, Info Panel visibility, and other layout side effects do not control whether the accepted archive item is rendered.

If a target sibling archive has no supported media, KiriView clears any displayed image and shows an error state explaining that the selected collection does not contain any supported media.

An archive that shows an error remains the current archive navigation position, so Previous Archive and Next Archive can continue to move to neighboring archives. This applies to an archive reached from a sibling archive and to an archive that the user opened directly.
