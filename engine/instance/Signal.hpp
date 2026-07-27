#pragma once
#include <vector>
#include <functional>
#include <algorithm>
#include <any>
#include <memory>

class ICallbackHolder {
public:
    virtual ~ICallbackHolder() = default;
};

template<typename... Args>
class CallbackHolder : public ICallbackHolder {
public:
    std::function<void(Args...)> callback;
    CallbackHolder(std::function<void(Args...)> cb) : callback(cb) {}
};


class SignalConnection; // Опережающее объявление
using AnyFunction = std::function<void(const std::vector<std::any>&)>;

class SoRawSignal {
public:
    virtual void erase(void* addr) = 0;
    virtual SignalConnection connect_any(AnyFunction fn) = 0;

    virtual ~SoRawSignal() = default;
};

class SignalConnection {
private:
    void* addr = nullptr;
    SoRawSignal* sgnlAddr = nullptr; 

    std::shared_ptr<bool> signal_alive;

    template<typename... Args> friend class Signal;

    SignalConnection(void* callback_addr, SoRawSignal* signal_ptr, std::shared_ptr<bool> alive_token) 
        : addr(callback_addr), sgnlAddr(signal_ptr), signal_alive(std::move(alive_token)) {}

public:
    SignalConnection() = default;
    ~SignalConnection() = default;

    SignalConnection(const SignalConnection&) = default;
    SignalConnection& operator=(const SignalConnection&) = default;
    SignalConnection(SignalConnection&&) noexcept = default;
    SignalConnection& operator=(SignalConnection&&) noexcept = default;

    void disconnect() {
        if (signal_alive && *signal_alive && sgnlAddr && addr) {
            sgnlAddr->erase(addr);
            sgnlAddr = nullptr;
            addr = nullptr;
        }
    }
};


template<typename... Args>
class Signal : public SoRawSignal {
    using Callback = std::function<void(Args...)>;
    using SharedCallback = std::shared_ptr<ICallbackHolder>;
    using Holder = CallbackHolder<Args...>;

protected:
    std::vector<SharedCallback> callbacks;
    
    std::shared_ptr<bool> alive_token;

public:
    Signal() {
        alive_token = std::make_shared<bool>(true);
    }

    ~Signal() override {
        if (alive_token) {
            *alive_token = false;
        }
    }
    
    SignalConnection connect(Callback callback) {
        SharedCallback b = std::make_shared<Holder>(callback);
        void* callback_addr = static_cast<void*>(b.get());
        
        this->callbacks.push_back(std::move(b));

        return SignalConnection(callback_addr, this, alive_token);
    }

    SignalConnection connect_any(AnyFunction fn) override {
        Callback typed_callback = [fn](Args... args) {
            std::vector<std::any> boxed_args = { std::any(args)... };
            fn(boxed_args);
        };
        
        return connect(std::move(typed_callback));
    }

    void fire(Args... args) {
        auto callbacks_copy = callbacks;

        for (const auto& item : callbacks_copy) {
            if (!item) continue;
            auto* holder = static_cast<Holder*>(item.get());
            if (holder && holder->callback) {
                holder->callback(args...);
            }
        }
    }

    void erase(void* addr) override {
        ICallbackHolder* target = static_cast<ICallbackHolder*>(addr);
        auto it = std::find_if(callbacks.begin(), callbacks.end(), [target](const auto& item) {
            return item.get() == target;
        });

        if (it != callbacks.end()) {
            callbacks.erase(it);
        }
    }
};
