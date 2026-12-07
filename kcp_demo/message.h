#pragma once

#include <string>

template <typename T> struct EchoMessage {
    T session_id;
    std::string data;
};
