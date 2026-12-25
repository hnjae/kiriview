# Extension Contracts

## Contract

A media source, thumbnail source, predecode planner, decoder, or image-sequence provider returns typed keys, capabilities, plans, demands, payloads, or completion results to its owning application runtime or supported dependency boundary. It must not mutate QML state, physical item state, public session state, platform action state, cache state, or image presentation directly.

Adapter APIs must not accept QML objects, mutable public projection objects, or platform action objects. If a capability needs Qt runtime data, the owner captures that data into a plain demand before calling the adapter.

## Identity

Durable identity is the stable identity for the thing being addressed. Freshness evidence is the owner's proof that a result still belongs to the accepted lifecycle. Reuse compares durable identity within one identity family, while completion acceptance also considers the required lifecycle freshness.

Boundary APIs must preserve identity families explicitly so code cannot accidentally compare ordinary files, opened-collection entries, thumbnails, predecode candidates, and provider work through one undifferentiated URL identity. Distinct value types and tagged values are valid implementations but are not the only permitted representation.

## Source Key Families

### Collection And Entry Keys

Image-document page keys identify a page URL plus its image-document source scope. Ordinary direct image pages use the direct media key. Opened-collection pages include the opened collection scope and page URL. Page keys preserve page kind so image and video rows do not share provider, thumbnail, or predecode capabilities by accident.

Opened-collection scope keys identify the backing collection file URL, collection root URL, and collection kind. Comic-book archive, general archive, and directory scopes are distinct even if URLs match. A collection entry key adds the entry URL relative to that scope and carries the page kind needed to keep playable video source devices separate from image byte reads.

Directory collection keys identify the directory scope root and selected entry. Directory traversal belongs to a collection-owned adapter or runtime, not to QML demand. Active-navigation thumbnail adapters do not use directory keys for cache writes.

## Adapter Contracts

### Media Entry Source Adapters

Archive entry paths are normalized as collection-relative logical paths. Collection access must reject absolute paths and traversal that escapes the archive root, and byte, metadata, thumbnail, and playback-device access must be authorized by an entry key from the current accepted collection snapshot.

Directory collection traversal must resolve entries within the selected root, exclude entries that resolve outside it, and prevent directory-link cycles. Consumers receive collection-relative identities and must not reopen entries through an unvalidated path.

Video playback source devices may be exposed only for collection entries whose storage backend can provide the final product's playable collection-video contract. Eligible video entries without playback devices remain available to navigation as unsupported-video rows. A returned video playback source device keeps backing archive, entry, and device lifetime behind the media entry source contract until the video source owner clears or supersedes it.

Failure payloads preserve a typed cause, backend, operation, collection URL, optional entry path, and raw diagnostic detail through the media entry source owner. Collection backends do not translate or localize failures. The consuming document, video, or thumbnail integration owner logs only a bounded, credential-free diagnostic projection and maps the typed failure to a stable localized user message when that owner projects the result into its broader application failure contract; only that projected user message may enter public UI state. Media entry source failures do not update document source state, page navigation, deletion state, thumbnails, playback state, or QML models directly.

### Supported Media Facts

Supported-media capability modules expose canonical extension, MIME-type, and collection-kind facts consumed by routing, open-dialog filters, desktop-file advertising, adjacent navigation eligibility, thumbnail eligibility, and decoder-route selection. Image-format policy owns advertised image extension and MIME-type metadata plus decoder-family selection as defined by [Decoder Contracts](#decoder-contracts). The supported-media capability boundary publishes canonical direct-video extension and MIME-type facts, and collection-access owners publish collection-kind and entry-playability capabilities. Qt/KDE adapters consume those facts and own localized file-dialog labels; no consumer may maintain a divergent supported-media list or become a second format-policy owner.

### Decoder Contracts

Decoder contracts are route based. Image-format policy owns advertised extension/MIME metadata, decoder-family capability, and byte/file-name classification that selects one decode route from plain bytes and file-name context. The decoder runtime executes the selected route and treats selected-decoder failure as final for that request. A selected route may invoke the Rust support static library for APNG decoding, SVG rasterization, or embedded metadata parsing, but the support result does not select a different route.

A decoder returns decoded static image, animation reader payload, metadata, unsupported, or failure; it must not route to another decoder or mutate document state. Failure payloads preserve selected route, decoder operation, typed cause, diagnostic detail, severity, and retryability without carrying user-facing text. Resource exhaustion remains distinguishable from other decode failures without parsing diagnostic text. The image-provider integration owner maps those source-neutral facts to stable localized application copy when it creates the load-failure projection, and backend or component diagnostic detail cannot become that copy.
