#pragma once

#include "core/actor/actor_commands.hpp"
#include "core/actor/actor_config.hpp"
#include "core/actor/reflected_actor.hpp"

#include <optional>
#include <string>

namespace obcx::actors {

namespace events {

struct ExampleRequested {
  std::string text;
};

struct ExampleBlockingRequested {
  std::string text;
};

struct ExampleHandled {
  std::string text;
};

inline void from_json(const common::json &document, ExampleRequested &message) {
  document.at("text").get_to(message.text);
}

inline void to_json(common::json &document, const ExampleRequested &message) {
  document = {{"text", message.text}};
}

inline void from_json(const common::json &document,
                      ExampleBlockingRequested &message) {
  document.at("text").get_to(message.text);
}

inline void to_json(common::json &document,
                    const ExampleBlockingRequested &message) {
  document = {{"text", message.text}};
}

inline void to_json(common::json &document, const ExampleHandled &message) {
  document = {{"text", message.text}};
}

} // namespace events

namespace commands {
struct ExampleCommand final : command::RequestMessage<ExampleCommand> {};
} // namespace commands

// clang-format off
struct [[=cfg::Label{"Example Actor", "示例 Actor"},
        =cfg::Description{"Optionally customize ExampleRequested reply IDs.",
                           "可自定义 ExampleRequested 的响应标识。"}]]
       [[=cfg::Wiring{R"([
  {"kind":"stage", "input":"obcx::actors::events::ExampleRequested"},
  {"kind":"stage", "input":"obcx::actors::events::ExampleBlockingRequested"},
  {"kind":"command", "command":"example"}
])"}]] ExampleConfig {
  [[=cfg::Label{"ID prefix", "标识前缀"}]]
  [[=cfg::Description{
      "Text before the colon in the ExampleRequested reply ID.",
      "ExampleRequested 响应标识中冒号前的文本。"}]]
  std::optional<std::string> id_prefix;
};
// clang-format on

class ExampleActor final : public core::ReflectedActor<ExampleActor> {
public:
  using config_type = ExampleConfig;

  auto prepare_generation(core::ActorContext &context)
      -> core::ActorPreparationResult;

  static constexpr auto command_contract() {
    return command::catalog(command::observe<commands::ExampleCommand>(
        "example", "Run the example actor command",
        command::re2(R"(^(?:example|example_alias)$)")));
  }

  auto handle(const events::ExampleRequested &request,
              const core::MessageEnvelope &message, core::ActorContext &context)
      -> core::ActorResult;
  auto handle(const events::ExampleBlockingRequested &request,
              const core::MessageEnvelope &message, core::ActorContext &context)
      -> core::ActorTask<core::ActorResult>;
  auto handle(const commands::ExampleCommand &request,
              const core::MessageEnvelope &message, core::ActorContext &context)
      -> core::ActorResult;

private:
  config_type config_;
};

} // namespace obcx::actors
