#include <iostream>
#include <exception>
#include <stacktrace>

#include "../instance/Instance.hpp"

Instance* CRASH_HANDLER_ROOT_POINTER = nullptr;

void crash_handler() {
    std::cerr << "\n\n[!!!] Crashed :< [!!!]" << std::endl;
    
    if (auto exc = std::current_exception()) {
        try {
            std::rethrow_exception(exc);
        } catch (const std::exception& e) {
            std::cerr << "[!] Error: " << e.what() << std::endl;
        }
    }

    #if __cpp_lib_stacktrace
        std::cerr << "\n[!] Stack:" << std::endl;
        std::cerr << std::stacktrace::current() << std::endl;
    #endif

    if (CRASH_HANDLER_ROOT_POINTER != nullptr) {
        try {
            std::cerr << "\n\nRoot dump:\n" << CRASH_HANDLER_ROOT_POINTER->toJSON(true).dump(4);
        } catch(const std::exception& err) {
            std::cerr << "\n\nCannot dump root :<\n" << err.what() << "\n" << std::endl;
        }
    } else {
        std::cerr << "\n\nAbout root: I don't had a Instance/Dream root at this moment or this is unsetted :<\n" << std::endl;
    }
    
    std::abort();
}