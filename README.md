# OBCX Actor Template

This repository is the canonical starting point for a native ABI 3 OBCX actor
package. It uses `ReflectedActor<Derived>`, typed `handle` overloads,
`ActorTask<ActorResult>`, canonical v2 `package.toml` metadata, the installed
OBCX SDK `>=2.8.0,<3.0.0` with input contract schema 3 and mandatory
sidecars, and `OBCXPackages.cmake`.
The package manifest stays at schema 2. Actor ABI 3 and input contract schema 3
are separate version checks. It contains no runtime adapter or alternate extension
system. See [bot SDK migration](docs/bot-sdk-migration.md) for the
compatibility boundary and validation status.

## Create An Actor

1. Copy or instantiate this repository as an actor-named project.
2. Update every required field in `package.toml`. Keep `package.kind = "actor"`,
   `actor.abi = 3`, `artifact.kind = "shared-library"`, and
   `actor.entrypoint = "obcx_create_actor_v2"`, and
   `actor.input_contract_schema = 3`. List only built and
   verified release targets in `artifact.platforms`.
3. Rename `ExampleActor` and its source files. Declare `artifact.target`,
   `artifact.export_target` and `artifact.name` in metadata; the constructor
   reads them instead of maintaining another CMake name/output list.
4. Define named message types with nlohmann ADL JSON conversions and implement
   public direct `handle` overloads returning `ActorResult` or
   `ActorTask<ActorResult>`. Keep bounded in-memory work synchronous, use
   `ActorContext::run_blocking` for synchronous database, filesystem, or
   CPU-heavy calls, and use `ActorContext::await_asio` for network, timer, or
   other Asio suspension.
5. For a platform command, derive one request type from
   `command::RequestMessage`, expose it with `command_contract()`, and handle
   that request like any other reflected actor message. Return exactly one
   correlated `command::CommandCompleted`; its `Continue` or `Consume` value
   controls whether the original `RawMessageEvent` enters ordinary pipelines.
   An optional `command::re2(...)` adds normalized full-match aliases while the
   ordinary command name remains the configuration, catalog, header, and
   invocation identity. Do not put a handler name or callable in the command
   declaration.
6. Describe stored input in `config_type` and parse it during generation
   preparation as shown below. Update any `cfg::Wiring` suggestions when you
   rename a message or command; they must match the exported contract.

`OBCX_ACTOR_EXPORT_V2` supplies the numeric ABI generation, factory,
destructor, actor name, actor version, and generated schema-3 input contract.
The runtime validates this contract before actor construction. Name and version
are inherited automatically from `package.toml` (`actor.name`, `package.version`);
do not declare `actor_name` or `actor_version` in C++. The existing one-parameter
`ReflectedActor<Derived>` base and export macro remain sufficient.

Build helpers also attribute `OBCX_INFO/WARN/ERROR` and other logging macros to
`[actor.name]`, including registered internal libraries and background work.
Core-owned code keeps `[core]`. No extra runtime logging configuration or manual
logger injection is required. Do not include another actor package's authoring
facade in the same translation unit; communicate through public message types.

`ExampleRequested` demonstrates the synchronous handler shape.
`ExampleBlockingRequested` demonstrates the blocking boundary:

```cpp
auto value = co_await context.run_blocking([input] {
  return synchronous_library_call(input);
});
```

The callable runs on the process blocking pool and the continuation returns
through the actor scheduler. It must not capture stack references that may
expire, and it must return an owned value rather than a reference or an Asio
awaitable. Do not move timers, sockets, bot sends, or an entire coroutine graph
onto this pool.

## Typed Reply In The Original Conversation

This optional helper is documentation, not an extra handler in the template.
The caller supplies the generation-owned `BotClient`, the admitted typed event
and explicit send limits from its own policy. Passing the original references
preserves the complete conversation scope without reconstructing native routes. The
installation's `Platform` is `OneBot11` or `Telegram`, and the message and
conversation IDs are variants of their platform-specific types. If a handler
needs a native ID, inspect the matching alternative with `std::get_if` rather
than parsing the event envelope.

```cpp
#include <core/bot/bot_client.hpp>
#include <core/bot/bot_events.hpp>

namespace example {
auto reply(obcx::bot::BotClient &bot, obcx::bot::MessageReceived received,
           obcx::bot::SendLimits limits)
    -> boost::asio::awaitable<obcx::bot::SendOutcome> {
  co_return co_await bot.send(obcx::bot::SendMessageRequest{
      .target = received.message.conversation,
      .body = {obcx::bot::RichText{obcx::bot::Text{"Received.", {}}}},
      .reply_to = received.message,
      .delivery = obcx::bot::DeliveryPolicy::SingleMessageOnly,
      .limits = limits,
  });
}
} // namespace example
```

An actor awaits this through `context.await_asio(...)`, not `run_blocking`.
Keep the generation-owned client alive throughout the await. Handle both
`SendReceipt` and `SendFailure`; a failure can still contain confirmed messages
and `output_details`, or indicate possible unconfirmed effects. Never treat such
an outcome as a reason to replay the whole request. This helper returns that
complete outcome rather than hiding it behind a success boolean.

## Build And Install

The supported baseline is Linux x86_64/arm64, CMake 3.30+, GCC 16.1+, C++26,
`-freflection`, and `__cpp_impl_reflection >= 202506L`.

Use core's `scripts/actor_build.py` with a frozen, matching installed SDK and
an explicit production workspace selecting `onebot-cxx.example`. Both the
`obcx-sdk` dependency and `compatibility.obcx` require `>=2.8.0,<3.0.0`.
CMake resolves the graph offline; see core's `packaging/actors/README.md` and
`docs/actor-configuration-schema.md`. Do not build an actor target in the live
core workspace: transitive rebuilding can replace the running core library.
Compilation uses at least six workers, or all available cores when load is low.
Moving from a host without sidecar support requires a separately approved core
restart, even though the input contract stays at schema 3. Building does not
deploy or restart anything.

The installed-SDK bootstrap requires `OBCX_PACKAGES_WORKSPACE`,
`OBCX_PACKAGES_CACHE`, `OBCX_PACKAGES_MODE`, `OBCX_PACKAGES_NETWORK` and
`OBCX_PACKAGES_STATE_DIR`, an explicit build configuration and SDK prefix.
Keep generated state outside package sources. A short `cmake -S .` command
alone does not supply the required workspace settings.

Use `obcx_install_actor(example_actor DESTINATION lib/obcx/actors)` instead
of a separate library install. Install the matching host first in a fresh
release prefix, then the Actor. On Linux the pair is `example.so` and
`example.actor.json`; keep `share/obcx/packages/onebot-cxx.example/package.toml`
as well. Run the SDK's `verify-release` after installation. Wrap later byte
changes in `fixup`, then run `verify-release` again. Never edit the JSON or pair it with a
replacement library. Even disabled entries need the verified pair.

中文：宿主及 SDK 均须满足 `>=2.8.0,<3.0.0`，不能仅凭 ABI 3 判断兼容。
用冻结的已安装 SDK 和 `scripts/actor_build.py` 在隔离目录构建。先将匹配的
宿主安装到全新发布目录，再用 `obcx_install_actor` 安装同目录下的库与生成的
`example.actor.json`，同时保留包清单。后续修改二进制须通过 SDK 的 `fixup`
执行，并以 `verify-release` 验证最终文件。禁用的条目也需要匹配的文件对；
不要手写 JSON 或只替换库。

## Dependencies

`package.toml` is the canonical identity, dependency, compatibility and publication
document. Declare `libraries`, logical `actors`, and `system` dependencies,
including the SDK, with explicit constraints and targets. `test_dependencies`
is separate. `packages.toml` supplies the source/provider bindings.

Use `obcx_add_actor(SOURCES ...)`; external links come from metadata. Internal
implementation and test targets must register with `obcx_package_target` and an
explicit role. Do not manually find/link undeclared external targets.

## Runtime Configuration

The actor name in runtime TOML must match the exported name. Message types are
fully qualified and must match the generated input contract exactly:

```toml
[actors.example]
library = "example"
enabled = true
partition = "conversation_id"

[actors.example.config]
id_prefix = "demo"

[command_runtime]
timeout_ms = 5000

[command_runtime.help]
page_bytes = 3500
maximum_pages = 10

[command_runtime.access.groups]
mode = "unrestricted"
entries = []

[command_runtime.access.users]
mode = "unrestricted"
entries = []

[[command_runtime.routes]]
actor = "example"
commands = ["example"]
platforms = ["telegram"]
bots = ["telegram_bot"]
fallback = "continue"

[pipelines.example]
source = "obcx::actors::events::ExampleRequested"

[[pipelines.example.stages]]
name = "handle_example"
actor = "example"
input = "obcx::actors::events::ExampleRequested"
output = "obcx::actors::events::ExampleHandled"
mode = "await"
```

The actor declaration is only a capability description. A route activates it
for explicit platform/bot scopes; the platform adapter detects syntax and the
runtime delivers `commands::ExampleCommand`. Catalog publication, when the
platform supports it, is aggregated by the runtime rather than performed by
the actor. RE2 patterns are matched only after platform syntax and bot-target
validation, are excluded from platform catalogs, and never change which typed
`handle` overload receives the request. Help bounds and both access policies
are explicit whenever routes exist. Core reserves `help`; actors cannot declare
or own it. Use exact platform, bot-installation, and native IDs for scoped
allowlists or denylists. Review the final route against the candidate Bot list.

### Reflected options / 反射配置

`src/example_actor.hpp` makes `ExampleConfig` the public `config_type` of
`ExampleActor`. The installed `core/actor/actor_config.hpp` supplies the
annotations and decoder. Declare fields without initializers. In
`prepare_generation`, read the immutable Actor view once per generation:

```cpp
config_ = cfg::parse<config_type>(context.config());
```

This declaration also generates `contract.config_schema_v1` in the sidecar.
Its only private path, `actors.example.config.id_prefix`, is an optional TOML
string. With no key or no private table, the optional stays empty. The
`ExampleRequested` handler preserves its existing `example:<id>` behavior;
explicit `""` emits `:<id>` and `"demo"` emits `demo:<id>`. Neither the schema
nor the editor supplies a value. Other private keys and non-strings are errors.
`cfg::Label` and `cfg::Description` supply English and Chinese text. The
`ExampleRequested` and `ExampleBlockingRequested` stage suggestions are
independent. Neither they nor the command suggestion activate routes or infer
outputs.

中文：以 `ExampleActor::config_type` 指向无成员初始值的 `ExampleConfig`。
`cfg::Label` 和 `cfg::Description` 分别提供英中双语标题和说明。SDK 用同一份
声明生成 `config_schema_v1`，并在每代准备时通过 `cfg::parse` 严格读取私有表。
唯一字段 `actors.example.config.id_prefix` 是可选字符串；不写字段或整个私有表
都保留缺席，原有处理器仍发出 `example:<id>`。显式空串产生 `:<id>`，不能把
两者混同。其他键或错误类型会被拒绝。同步与阻塞处理阶段分别建议，阶段和命令均须另行确认。

Keep any derived settings on the actor instance. Do not call
`ConfigLoader::instance()`, use mutable namespace globals/function statics for
configuration, or read configuration in the factory constructor. Bot
installations, their component registries and transports are process-owned and
are not actor services. Ordinary bot operations use the injected `BotClient`
and typed conversation/message references; only explicit platform SDK bindings
use the controlled gateway internally. Never construct CQ segments, native file
IDs or topic routes in an ordinary reply. This minimal actor has no bot calls and
does not acquire a client or query self merely to demonstrate SDK migration.
Changing bot installation or database-instance definitions requires a separately
authorized process restart.

## Layout

```text
.
├── package.toml
├── CMakeLists.txt
└── src/
    ├── example_actor.cpp
    └── example_actor.hpp
```
