# N2 IOT firmware stability patch

Changes in this patch:
- Added strict parameter and range validation for relay, timer, timer-cancel, and schedule endpoints.
- Relay output latch is preloaded before switching the GPIO to OUTPUT to reduce boot-time glitches.

Compatibility:
- Existing dashboard URLs and query parameters are preserved.
- `/api/relay` remains GET to keep the bundled dashboard compatible.

Validation still required on hardware: relay polarity, boot behavior, AP-only operation, router loss/recovery, timer and schedule behavior.
