# Contributing

Start from development. Create one local integration branch per upstream revision. Keep network services, wire validation, interpolation and game-specific calls separate. Use synthetic inputs and document the red and green tests for each change. Include source provenance, licensing, threat-model changes, measurements, regression risks and rollback. Avoid changes to the user's runtime, security policies or unrelated files. Keep proprietary code, executable downloads, secrets and game assets out of the repository.

Before a stable promotion, independently verify the source and artifacts, pass the offline suite and live loopback, reproduce a clean two-PC session and inspect native behavior. A passing parser test alone is insufficient.
