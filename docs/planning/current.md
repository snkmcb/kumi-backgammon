# Current tasks

Move entries here from the [backlog](backlog.md) using the [task lifecycle](direction.md#task-lifecycle). Remove them when they meet the [completion criteria](direction.md#completion-criteria).

## Active

### BG-007 — First standalone package (P0)

After both board modes work, run the [release review](../development/checks.md#release-review) on an extracted Windows build. Document the verified environment, controls and single-game scope.

- [Local package review](../development/checks.md#bg-007-local-review) passed on Windows x64. See the [player guide](../development/PLAY.txt).
- The [v0.1.0 review](../development/checks.md#v010-package-review) covers the manual workflow, publication and desktop tests of both hosted ZIPs.
- Repeat the published ZIP test on a Windows x64 machine without developer tools. Record the OS build, GPU, driver and test results.
- Obtain and record confirmation of the product name, trademark review and redistribution terms.
- The host packages the existing [embedded views](../development/integration.md) and shaders. No new Kumihimo request is needed.

### BG-010 — Accessible HUD (P1)

The font work can proceed alongside BG-007 because it uses the local desktop build and leaves the published ZIP unchanged.

- [Embedded Inter](../development/integration.md#embedded-text) now covers the English board and buttons. Both modes and the composition probe passed Vulkan validation. The extracted package passed with both font licenses.
- The [HUD tests](../development/checks.md#hud-checks) passed for Japanese fallback, scaled layouts, focus geometry and reduced-motion opening rolls in both modes. The Japanese pack stays in the test checkout. [Existing Kumihimo APIs](../development/integration.md#embedded-text) cover this work.
- Visually check narrow windows, focus contrast and mixed-DPI transitions. Persist reduced motion with BG-009 preferences and verify complete games in both modes with effects disabled.

<!--
### BG-NNN — Title

- Priority and prerequisites
- Purpose and scope
- Acceptance checks
- Progress and findings
- Remaining work
- Verification results and limitations
- Kumihimo feedback decision and link to the evidence
-->
