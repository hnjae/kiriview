# Runtime Composition

Production composition joins application, shell, session, and effect collaborators before commands can be dispatched, independent of their physical construction site. A visual host that exists only after UI object creation may be attached by the composition owner at that creation boundary, but QML component-completion code must not become the authority for joining domain or runtime collaborators. QML may continue to report current UI-local facts after the graph is complete.

Creation of the sole application QML root is a startup composition boundary. A failed or null root is terminal, cannot enter the steady-state application event loop, and produces an owned nonzero startup outcome without attaching the visual host or dispatching the initial source.

Application event-loop exit begins dependency-ordered runtime shutdown rather than ending ownership immediately. The composition owner destroys the QML roots, windows, viewport items, and scene-graph resources while the application dispatcher remains alive, then waits at the image-viewport provider cleanup boundary before provider affinities or the application dispatcher can be torn down. Shutdown completion does not depend on broadly delivering unrelated queued application work.
