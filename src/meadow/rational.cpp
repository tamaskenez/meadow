#include "meadow/rational.h"

namespace detail
{
void rational_check_failed(const char* message)
{
#if MEADOW_HAS_ABSL
    LOG(FATAL) << "Rational: " << message;
#else
    meadow_check_failed_handler(message);
#endif
}
} // namespace detail
