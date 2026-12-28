# Bot SDK migration

This actor requires OBCX SDK/core `>=2.8.0,<3.0.0`, actor ABI 3, input
contract schema 3 and the generated `example.actor.json` beside the library.
The manifest format remains schema 2 and the export macro remains
`OBCX_ACTOR_EXPORT_V2`. ABI-2 builds must be rejected before factory
execution. The typed reply example forwards the original `Platform`-scoped
conversation and variant message ID without parsing native routes.

## Actor-owned scope

- [x] Keep package 0.2.0, raise both compatibility floors and the CMake SDK
  minimum to 2.8.0, and use the paired install rule.
- [x] Reflect the optional `id_prefix` and parse it from the generation view. See [author notes](../README.md#runtime-configuration).
- [x] Preserve existing synchronous/blocking handlers, event emission, correlated command completion and `Propagation::Consume`; do not add artificial bot/network calls.
- [ ] Verify the new README typed-reply helper against the final frozen SDK headers. The candidate example uses only original typed references and explicit caller-supplied limits; it is documentation, not a new handler.
- [ ] Build with `scripts/actor_build.py` against the matching frozen SDK; verify generated contract/schema gate and record evidence.

The earlier frozen SDK 2.7.0 build predates mandatory sidecars. It does not
verify the current package, loader, or README helper. See core's
`packaging/actors/README.md` for the current build and verification steps.

## Build boundary

Use the core packaging guide to create a new immutable SDK snapshot, then select
`onebot-cxx.example` in the isolated actor build helper. All required workspace,
cache, mode, configuration and logging choices remain explicit. Use at least six
parallel workers, or all available cores when load is low. Do not compile actor
targets in the live core workspace or overwrite a previously frozen SDK.

A compatible rollback restores the matching core/SDK/Actor/UI/configuration set;
loading this schema-3 package into an old process is not a rollback path.

## Publication metadata

- [ ] Synchronize this actor's updated compatibility ranges in the independent registry source
  (`local_actor/actor-registry` in the development workspace), regenerate its
  deterministic metadata-only index with the authoritative package tool, and
  update core's conformance mirror. Do not advertise unbuilt downloads, commit
  publication pins or publish without separate authorization.

Earlier index checks covered the preceding manifest only. Revalidate the new
metadata independently of the frozen-build/loader/runtime gates above. See core's
`packaging/actors/bot-sdk-cutover.md` for the matching-set rollback inventory.

The registry is publishing metadata, not another actor. Core's `actor-registry/`
is only its conformance snapshot, not a competing metadata authority.
