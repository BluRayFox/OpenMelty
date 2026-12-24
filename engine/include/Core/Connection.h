#pragma once

#include <memory>

namespace Engine {

    namespace Detail {
        struct ConnectionState {
            bool Connected = true;
        };
    }

    class Connection {
    public:
        Connection() = default;

        void Disconnect() noexcept {
            if (auto State = StateRef.lock()) {
                State->Connected = false;
            }
            StateRef.reset();
        }

        bool Connected() const noexcept {
            const auto State = StateRef.lock();
            return State && State->Connected;
        }

    private:
        explicit Connection(const std::shared_ptr<Detail::ConnectionState>& State)
            : StateRef(State) {}

        std::weak_ptr<Detail::ConnectionState> StateRef;

        template<typename... Args>
        friend class EventBase;
    };

}
