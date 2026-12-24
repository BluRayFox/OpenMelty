#pragma once

#include "Core/Connection.h"

#include <algorithm>
#include <deque>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace Engine {

    enum class EventType {
        Immediate,
        Deferred
    };

    template<typename... Args>
    class EventBase {
    public:
        explicit EventBase(EventType Type = EventType::Immediate)
            : Type(Type) {}

        ~EventBase() {
            Clear();
        }

        EventBase(const EventBase&) = delete;
        EventBase& operator=(const EventBase&) = delete;
        EventBase(EventBase&&) = delete;
        EventBase& operator=(EventBase&&) = delete;

        Connection Connect(std::function<void(Args...)> Callback) {
            if (!Callback) {
                return {};
            }

            auto State = std::make_shared<Detail::ConnectionState>();
            auto NewSlot = std::make_shared<Slot>(Slot{State, std::move(Callback)});
            Slots.push_back(NewSlot);
            return Connection(State);
        }

        void Fire(Args... Arguments) {
            if (Type == EventType::Deferred) {
                Queue.emplace_back(std::move(Arguments)...);
                return;
            }

            Dispatch(Arguments...);
        }

        void Process() {
            if (Type != EventType::Deferred || Processing || Queue.empty()) {
                return;
            }

            Processing = true;
            auto Pending = std::move(Queue);
            Queue.clear();

            for (auto& Invocation : Pending) {
                std::apply([this](auto&... Values) {
                    Dispatch(Values...);
                }, Invocation);
            }

            Processing = false;
            Compact();
        }

        void Clear() {
            for (const auto& CurrentSlot : Slots) {
                CurrentSlot->State->Connected = false;
            }

            Slots.clear();
            Queue.clear();
        }

    private:
        struct Slot {
            std::shared_ptr<Detail::ConnectionState> State;
            std::function<void(Args...)> Callback;
        };

        using Invocation = std::tuple<std::decay_t<Args>...>;

        void Dispatch(Args... Arguments) {
            // Snapshotting prevents newly connected callbacks from running
            // during the dispatch that registered them.
            const auto Snapshot = Slots;

            for (const auto& CurrentSlot : Snapshot) {
                if (CurrentSlot->State->Connected) {
                    CurrentSlot->Callback(Arguments...);
                }
            }

            Compact();
        }

        void Compact() {
            Slots.erase(
                std::remove_if(Slots.begin(), Slots.end(), [](const auto& CurrentSlot) {
                    return !CurrentSlot->State->Connected;
                }),
                Slots.end()
            );
        }

        EventType Type;
        std::vector<std::shared_ptr<Slot>> Slots;
        std::deque<Invocation> Queue;
        bool Processing = false;
    };

    template<typename... Args>
    class PublicEvent {
    public:
        explicit PublicEvent(EventType Type = EventType::Immediate)
            : Base(Type) {}

        Connection Connect(std::function<void(Args...)> Callback) {
            return Base.Connect(std::move(Callback));
        }

        void Fire(Args... Arguments) {
            Base.Fire(std::move(Arguments)...);
        }

        void Process() {
            Base.Process();
        }

        void Clear() {
            Base.Clear();
        }

    private:
        EventBase<Args...> Base;
    };

    template<typename... Args>
    using Event = PublicEvent<Args...>;

    template<typename... Args>
    class EngineEvent {
    public:
        explicit EngineEvent(EventType Type = EventType::Immediate)
            : Base(Type) {}

        Connection Connect(std::function<void(Args...)> Callback) {
            return Base.Connect(std::move(Callback));
        }

    private:
        void Fire(Args... Arguments) {
            Base.Fire(std::move(Arguments)...);
        }

        void Process() {
            Base.Process();
        }

        EventBase<Args...> Base;

        friend class EngineEventAccess;
    };

}
