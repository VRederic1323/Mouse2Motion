#pragma once
// Only used in the test build. An absent optional property has no value.
// A missing Space returns 0, so neither of the screen-space branches runs.
template<class T>
inline T read_optional(uevr::API::UObject* owner, const wchar_t* name) {
    if (!owner || !name || !*name) return T{};
    const auto slot = owner->get_property_data<T>(name);
    return slot ? *slot : T{};
}
