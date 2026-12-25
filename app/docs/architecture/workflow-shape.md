# Workflow Shape

## Ownership-Preserving Workflow Boundary

Workflows that update visible state must distinguish committed public state from pending targets. They publish the new state only after the resources required for that state are ready, unless the user-visible spec explicitly defines an intermediate placeholder or retained-display state.

## Image Document Workflow

Image-open transitions preserve invariant-coupled document facts: source URL, source kind, displayed location, loading, status, error text, sibling archive navigation, unsupported opened-collection video, playable opened-collection video handoff, and embedded metadata. Resource owners may prepare decoded images and metadata, but publication of those facts happens only through the image-document workflow owner.

Same-scope image-to-image active navigation is a target-selection workflow rather than a scope replacement. The workflow preserves the active scope and compatible source resources while applying the transitions defined by [Navigation](../spec/navigation.md) and [Image Display](../spec/image-display.md).

Source replacement remains the workflow for top-level source assignment, active scope changes, image-to-video or video-to-image mode changes, empty/error clearing, and sibling archive navigation that changes the opened collection scope.

Image-document source-load effects resolve requested source URL, displayed opened-collection scope, sibling archive URL, and directly opened source facts into an opened-collection scope command before crossing into collection source lifetime code. Production filesystem and archive probing belongs to a resolver or adapter boundary that supplies resolved facts; pure image-load planning consumes those facts and must not perform host-environment probes.

The media-entry source boundary owns reuse for an already resolved opened-collection scope. It must not depend on image-document source-load requests or image-load planning representations.

## Candidate Snapshot Consumers

The direct-media candidate owner may observe changes for a currently supported scope. It publishes only the newest accepted candidate view. A failed or resource-rejected live observation makes navigation unavailable without replacing it with an empty or partial candidate view, while the current media remains usable and observation may recover. The owner treats a missing current item as removal only after a successful complete snapshot for that same scope has confirmed the item; first discovery without the current item and unavailable refresh outcomes do not establish a removal transition.

Opened collection foreground loading and image-document predecode planning may reuse a confirmed page candidate snapshot only when the snapshot source matches the requested opened-collection or directory source. Pending refreshes, deletion fallback that changes the retained list, sibling archive navigation that changes scope, and direct-media source replacement invalidate or replace the reusable snapshot before downstream consumers can rely on it.

## Routing And Dispatch

Opened collection video routing is separate from ordinary direct media routing. When the active opened collection selection resolves to an eligible playable video entry, the session keeps the opened collection active-navigation context, asks the media-entry source boundary for a playback source device, and assigns that device to the video document while preserving the collection entry URL as public source identity.

Eligible archive entries and directory collection entries may both provide playback source devices. Ineligible archive video entries remain in image-mode opened-collection context as unsupported-video placeholders. This path must not synthesize a direct media scope, remount the archive through the direct-media navigation-source path, or reuse the direct-video playback-preparation boundary.

Video-mode adjacent navigation, scan navigation, and shared Previous, Next, First, and Last commands dispatch through the document-session active navigation projection. Direct video mode and opened collection video mode differ by the active scope supplied to the session; shortcut handlers, toolbar actions, and video controls must not hard-code ordinary direct media navigation when the active video belongs to an opened collection.
