#pragma once
#include <windows.h>
#include <type_traits>

// One game-thread writer, one Present reader. Only copy plain data while
// locked. No renderer calls, allocation or MSVC runtime mutex in this path.
namespace target {
template<class T> class PanelFrame {
    static_assert(std::is_trivially_copyable_v<T>);
    SRWLOCK lock=SRWLOCK_INIT;
    T frame{};
public:
    PanelFrame()=default;
    PanelFrame(const PanelFrame&)=delete;
    PanelFrame& operator=(const PanelFrame&)=delete;
    void publish(const T& next) noexcept {
        AcquireSRWLockExclusive(&lock);
        frame=next;
        ReleaseSRWLockExclusive(&lock);
    }
    T read() noexcept {
        AcquireSRWLockShared(&lock);
        const T copy=frame;
        ReleaseSRWLockShared(&lock);
        return copy;
    }
};
}
