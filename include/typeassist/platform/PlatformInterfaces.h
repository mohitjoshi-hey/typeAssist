#pragma once

#include <optional>

#include <typeassist/platform/InputPlan.h>
#include <typeassist/platform/RawKeyEvent.h>

// Resolves a raw key event into a character, if the event produces one.
class ICharacterResolver {
public:
    virtual ~ICharacterResolver() = default;
    virtual std::optional<char> resolve(const RawKeyEvent& event) const = 0;
};

// Executes an input plan and reports whether every step succeeded.
class IInputSink {
public:
    virtual ~IInputSink() = default;
    virtual bool execute(const InputPlan& plan) = 0;
};

// Reports whether the focused context can safely receive processed text.
class ITextContext {
public:
    virtual ~ITextContext() = default;
    virtual bool isSuitable() const = 0;
};
