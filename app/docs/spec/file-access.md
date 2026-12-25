# File Access

## Supported Sources

### Direct Files

KiriView opens user-selected direct image URLs, including local files and KDE-supported remote URLs such as `smb://`.

Supported image extensions are AVIF (`.avif` and `.avifs`), BMP, camera RAW (`.3fr`, `.arw`, `.bay`, `.bmq`, `.cr2`, `.cr3`, `.crw`, `.cs1`, `.cs2`, `.dcr`, `.dng`, `.erf`, `.fff`, `.iiq`, `.k25`, `.kdc`, `.mdc`, `.mef`, `.mos`, `.mrw`, `.nef`, `.nrw`, `.orf`, `.pef`, `.raf`, `.raw`, `.rdc`, `.rwl`, `.rw2`, `.sr2`, `.srf`, `.srw`, and `.x3f`), GIF, HEIF (`.heic`, `.heics`, `.heif`, `.heifs`, `.hif`, `.avci`, and `.hej2`), JPEG, JPEG 2000 (`.jp2`), JPEG XL (`.jxl`), PNG, SVG, TIFF (`.tif` and `.tiff`), and WebP, case-insensitively.

SVG support is limited to plain, uncompressed SVG content. Gzip-compressed SVG or SVGZ content is unsupported even when it has a `.svg` file name and fails with the ordinary image-load failure state.

JPEG-compressed HEIF files use the generic HEIF extensions because they do not have a dedicated extension.

KiriView opens direct video URLs as direct media items for MP4, M4V, and MOV files, case-insensitively.

Direct video playback supports local paths, `file://` URLs, and HTTP(S) URLs.

Other direct-video URL schemes are unsupported unless they are separately supported archive-entry URLs as described below, and opening one follows the ordinary video-open failure behavior.

SMB URLs remain supported for direct images but not for video playback. Opening an `smb://` video follows the ordinary video-open failure behavior.

Direct image and video source identity follows [Direct Media Source Identity](#direct-media-source-identity).

### Archive Entry URLs

KiriView opens KDE-supported archive-entry URLs such as `zip://`, `tar://`, and `sevenz://` as single direct media URLs when those URLs point at supported image or direct video files.

When KDE supplies a local KIOFuse path for an archive entry, KiriView restores the corresponding archive-entry URL only when the active KIOFuse service confirms the exact local-path mapping. A local path that merely resembles a KIOFuse layout remains an ordinary local direct media URL and keeps its local containing directory as its adjacent-media scope.

Opening a KDE-supported archive-entry URL does not open the whole archive as an archive collection. Opening the backing archive file itself uses the opened-collection rules.

### Opened Collections

KiriView opens local `.cbz`, `.cbt`, `.cb7`, and `.cbr` comic book archives. It also opens local `.zip`, `.tar`, `.7z`, and `.rar` general archives when they are directly provided, such as through a startup argument or the open dialog's `All files (*)` filter.

Any directly opened archive becomes the current archive collection and displays its first supported media item. MP4, M4V, and MOV entries play only when they are uncompressed stored ZIP entries inside local CBZ or ZIP archives, or plain TAR entries inside local CBT or TAR archives; other supported video entries display the unsupported-video placeholder.

An archive entry whose name KiriView cannot decode does not prevent the other entries of that archive from opening.

KiriView reads a ZIP entry name that is valid UTF-8 as UTF-8. It decodes any other name with the legacy encoding of the user's locale language, such as CP949 for Korean or CP932 for Japanese. If the locale language has no legacy encoding or the name is not valid in it, KiriView decodes the name as CP437, so every ZIP entry has a name.

KiriView reads ZIP entries that are uncompressed or compressed with Deflate. An entry that uses another compression method or encryption fails with the ordinary image-load failure state. The other entries of the archive remain usable.

### Directory Collections

When a video is opened from a directly opened local directory collection, KiriView plays MP4, M4V, and MOV files from the directory entry.

KiriView opens local directories only when they are directly provided, such as through a startup argument, file URL, or drop. When a local directory is opened directly, KiriView uses that directory as the current directory collection and displays the first supported media item inside that directory tree. If the first supported item is a video, KiriView plays it.

Opening a directory URL creates a directory collection and does not create a video-capable direct media scope.

Directory collections use the same recursive supported-media page ordering as archive collections, with page names based on directory-relative paths such as `chapter/page001.png`.

Recursive traversal is confined to the selected directory's resolved root. Entries whose resolved targets are outside that root are excluded from the collection.

If a directly opened archive or directory collection contains no supported media, KiriView clears any displayed media and shows an error state explaining that the selected collection does not contain any supported media.

KiriView opens a directly selected archive or directory collection only when its complete recursive entry set fits the application's safe collection-enumeration limits. If the collection exceeds those limits, opening fails without publishing or retaining a partial page list, and the error state explains that the selected collection is too large to open. Clearing or replacing a collection while enumeration is pending does not publish candidates or an error from the superseded collection.

Errors shown while opening or reading media from a directly opened archive or directory collection use collection-neutral wording such as "selected collection" unless the failed operation specifically concerns an archive file, archive URL scheme, or archive format.

If the encoded bytes for an image or opened-collection image entry exceed the resources KiriView can safely admit, the load fails without publishing that image or a partial result. Foreground display reports the ordinary image-load failure state, while thumbnail generation leaves the thumbnail unavailable; any previously retained replacement content follows the normal failed-replacement behavior.

If decoding or composing a supported animated image would require more temporary decoded workspace than KiriView can safely admit, the work fails without publishing new pixels or a partial animation frame. Foreground display reports the ordinary image-load failure state, thumbnail generation leaves the thumbnail unavailable, and background preparation does not replace an existing prepared result.

Background work for other images yields decoded-memory capacity to selected-image loading and visible-detail work. When a selected image fits the hard safety limits but decoded memory is temporarily occupied, it remains loading until capacity becomes available instead of reporting a resource-limit failure. An image whose own production exceeds a hard safety limit still follows the ordinary image-load failure behavior.

### Advertised Entry Points

General archives are not advertised through the desktop file's file associations, the open dialog's default image, video, and comic book filter, or sibling archive navigation.

Directly opened directories are not advertised through the desktop file's file associations, the open dialog's default image, video, and comic book filter, or sibling archive navigation.

KiriView's open dialog default filter includes supported image files, supported direct video files, and supported comic book archive files.

KiriView's desktop file advertises file-manager Open With handling for supported image, supported direct video, and comic book archive MIME types. For direct videos, the advertised MIME types are `video/mp4` and `video/quicktime`.

## Direct Media Source Identity

The public source URL for a direct image or direct video is the URL requested through startup input, drop, the open dialog, or navigation, including when that URL addresses an individual KDE-supported archive entry.

An accepted direct-media selection becomes the selected source and error context immediately. A successful open keeps that requested URL as the public source. A failed open also keeps the failed requested URL as the public source and error context rather than exposing a previous item or an internal access location.

During image navigation, the selected source may differ temporarily from the displayed image URL because KiriView accepts the replacement before the selected image is ready. Any retained previous pixels remain only as the non-interactive fallback defined in [Navigation](navigation.md#pending-selection-and-loading).

Any temporary, local, mounted, cached, or otherwise prepared representation used to read or play a direct media item is private and never becomes its public source. Routing and error context use the requested direct media URL. Titles, navigation, and operation targets use the selected or displayed public identity required by their subject specifications; in particular, direct-video preparation never changes the URL used for its title, adjacent navigation, or deletion.

Media inside a directly opened archive or directory collection keeps the collection entry as its user-facing media identity while collection routing and collection-level operations remain bound to the opened collection scope. Preparing an eligible collection video for playback must not create a direct media scope.

## Flatpak Access

In Flatpak, adjacent direct media navigation can list neighboring files under `home`, `/media`, `/mnt`, `/run/media`, and `$XDG_RUNTIME_DIR/gvfs`.

In Flatpak, KiriView grants only the specific sandbox access needed for selected direct-video playback and does not expose the entire user runtime filesystem for playback.

In Flatpak, KiriView shares generated thumbnails with the desktop thumbnail store when that sharing is available.

Files outside those paths remain available only when explicitly provided by the XDG portal.

Only a host-path mapping authenticated as belonging to the selected XDG document-portal entry may change that entry's adjacent-media navigation scope. Extended attributes or other metadata on an ordinary local file do not redirect navigation, sibling discovery, monitoring, thumbnails, or operation targets to another location.

In Flatpak, KiriView can also request write access to those same locations for file deletion.

## Deletion

When an image, direct video, playable collection video, or opened-collection unsupported-video placeholder has a current deletion target, Delete requests moving that target to trash and Shift+Delete requests permanently deleting that target.

The actions are available from the application menu or menubar File menu and through their shortcuts, but not from the toolbar.

Before the file operation begins, the desktop confirmation identifies the exact deletion target and allows the user to cancel.

If the operation is canceled, the current media item remains open and no notification is shown. If it fails, the current media item remains open and the file operation error is shown as an in-app toast notification.

In Flatpak, moving a local target to trash uses the host desktop trash namespace: the host `$XDG_DATA_HOME/Trash` for targets on that filesystem and a secure filesystem-local trash when available for targets on other filesystems. If the host-visible trash is unavailable, the operation fails with the target unchanged instead of using the sandbox-private trash or permanently deleting the target.

While an accepted deletion request is awaiting confirmation or completion, Move to Trash and Delete Permanently are disabled and additional deletion activation does not start another operation.

The deletion target is the displayed image URL for ordinary images, remote URLs, and images opened directly from KDE-supported archive URLs such as `zip://`.

The deletion target is the original direct media URL for direct videos, including videos opened directly from KDE-supported archive URLs such as `zip://`, regardless of any playback preparation needed to play the video.

When the displayed media item is inside a directly opened local archive collection, the deletion target is the archive file itself rather than the currently displayed internal entry.

When the displayed media item is inside a local directory collection opened directly by KiriView, the deletion target is the directory itself rather than the currently displayed file. Confirming the deletion deletes the entire directly opened directory.

After deletion succeeds, KiriView immediately clears the deleted image or stops playback for the deleted video.

For ordinary direct media URL scopes, KiriView then opens the next supported media item in the current direct media scope when possible, falls back to the previous supported media item when no next item exists, and otherwise shows the empty state.

Archive collection and directly opened directory collection deletion keep their collection-specific fallback behavior.

After deleting a directly opened comic book archive, KiriView opens the first supported media item in the next sibling comic book archive when possible, falls back to the first supported media item in the previous sibling comic book archive, and otherwise shows the empty state.

After deleting a directly opened general archive, KiriView shows the empty state.

After deleting a directly opened directory collection, KiriView shows the empty state.

## Live Directory Updates

When the current navigation scope is the local `file://` parent directory of an ordinary opened direct image or video file, KiriView keeps that directory's supported-media list live.

External additions and removals update the page number, total item count, and first/last boundary state.

If an initial ordinary sibling listing or live refresh fails, or its complete result exceeds KiriView's safe sibling-discovery limits, the current media item remains usable but sibling navigation becomes unavailable and exposes no stale or partial item count. A later successful complete admitted refresh restores the supported-media list.

If the currently displayed local image or video is removed outside KiriView, KiriView immediately clears that image or stops playback for that video, opens the next supported media item in the same sorted directory order when possible, falls back to the previous supported media item when no next media item exists, and otherwise shows the empty state.

Non-local URL scopes, explicit archive URL scopes such as `zip://`, directly opened archive collections, and directly opened recursive directory collections are snapshots and do not guarantee live external update handling.

## Current Media Target

The current media target is the current media item for Open With and information-panel file actions. It is distinct from the deletion target.

For direct images, remote images, direct videos, and media opened directly from KDE-supported archive URLs such as `zip://`, the current media target is the displayed or original direct media URL.

For media items displayed inside a directly opened local directory collection, the current media target is the currently displayed image or playable collection video file inside that directory.

For media items displayed inside a directly opened local CBZ, CBT, CB7, ZIP, TAR, or 7Z archive collection, including playable collection videos and unsupported-video placeholders, the current media target is the currently displayed internal media URL when that URL uses a KDE-supported archive scheme such as `zip://`, `tar://`, or `sevenz://`.

For media items displayed inside a directly opened local CBR or RAR archive collection, the current media target is unavailable for Open With, Copy File Path, and Open Containing Folder because the displayed entry has no desktop-openable media URL.

An opened-collection unsupported-video placeholder counts as an available current media item for Open With and Info Panel file actions when its current media target is available. It does not count as a playable video.

## File Name Display

KiriView shows file names and collection entry paths in composed Unicode form (NFC). A name stored in decomposed form (NFD), as macOS writes it, therefore looks the same as its composed equivalent.

Composition changes only the displayed text. Opening, navigation, deletion, and copied paths use the stored name.

## Open With

The Open With action opens the current media target with another application and delegates application selection and launching to the desktop open-with flow.

Open With is disabled when the current media state is empty, loading, or failed, or when KiriView cannot derive a desktop-openable current media URL. Canceling the desktop open-with flow leaves KiriView unchanged and does not show an in-app notification.

## Info Panel File Actions

The Info Panel's Copy File Path action copies the current media target's display path to the clipboard. Display paths decode percent-encoded URL path text for user readability.

For local file URLs, Copy File Path copies the local file path. For non-local KDE-supported URLs, it copies the readable URL path for the current media target.

Copy File Path is disabled when the current media target is unavailable.

For media inside a directly opened local CBZ, CBT, CB7, ZIP, TAR, or 7Z archive collection, the Info Panel's Open Containing Folder action opens the archive root as a browsable location in the file manager so the complete archive contents are visible.

For other supported current media targets, Open Containing Folder opens the target's parent location in the file manager and selects or highlights the target when the desktop environment supports it.

Open Containing Folder is available for local file targets and KDE-supported URLs with a parent location. It is disabled when no media target is available or when KiriView cannot derive a containing location.
