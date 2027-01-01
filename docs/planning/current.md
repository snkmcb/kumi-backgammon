# Current tasks

Move entries here from the [backlog](backlog.md) using the [task lifecycle](direction.md#task-lifecycle). Remove them when they meet the [completion criteria](direction.md#completion-criteria).

## Active

### BG-007 — First standalone package (P0)

After both board modes work, run the [release review](../development/checks.md#release-review) on an extracted Windows build. Document the verified environment, controls and single-game scope.

- [Local package review](../development/checks.md#bg-007-local-review) passed on Windows x64. See the [player guide](../development/PLAY.txt).
- Before publishing, confirm the product name, trademark review and redistribution terms. Repeat the extracted test on a machine without developer tools.
- The host packages the existing [embedded views](../development/integration.md) and shaders. No new Kumihimo request is needed.

The [tag workflow](../development/checks.md#tagged-windows-releases) and local CPU package are ready for review. Run the manual workflow and finish the outstanding release review before pushing a release tag.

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
