#pragma once
#include <vector>
#include <memory>
#include <functional>
#include <algorithm>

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

class SoRawSignal {
public:
    virtual void erase(void* addr) = 0;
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
    using UniqueCallback = std::unique_ptr<ICallbackHolder>;
    using Holder = CallbackHolder<Args...>;

protected:
    std::vector<UniqueCallback> callbacks;
    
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
        UniqueCallback b = std::make_unique<Holder>(callback);
        void* callback_addr = static_cast<void*>(b.get());
        
        this->callbacks.push_back(std::move(b));

        return SignalConnection(callback_addr, this, alive_token);
    }

    void fire(Args... args) {
        size_t size = callbacks.size();
        for (size_t i = 0; i < size; ++i) {
            if (i >= callbacks.size()) break; // Защита на случай удаления внутри fire
            
            auto* holder = static_cast<Holder*>(callbacks[i].get());
            if (holder) {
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
