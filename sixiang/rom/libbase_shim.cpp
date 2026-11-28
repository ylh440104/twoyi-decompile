/*
 * libbase shim for the API 37 guest `init`.
 *
 * The linker's first complaint after libvendorsupport.so was satisfied (see
 * rom/libvendorsupport_stub.c):
 *
 *   cannot locate symbol
 *   _ZN7android4base4JoinIRKNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEcEES9_OT_T0_
 *   referenced by system/bin/init
 *
 * That is `android::base::Join(std::vector<std::string> const&, char)`. It is a
 * template in libbase, so API 37's libbase.so exports the instantiation and the
 * API 33 one on this phone does not. Providing the instantiation ourselves is
 * enough to keep the linker walking.
 *
 * Build (CI, where the NDK lives -- this cannot be built with the musl gcc in
 * the proot: the symbol has to use bionic's libc++ ABI):
 *
 *   $NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++ \
 *       -O2 -fPIC -shared -std=c++17 -static-libstdc++ \
 *       -o sixiang/rom/out/libbase.so sixiang/rom/libbase_shim.cpp
 *
 * `-static-libstdc++` keeps it from pulling a second libc++ into the guest's
 * namespace; if the linker then complains about libc++ symbols that init itself
 * provides, switch to plain `-lc++_shared` and ship that too.
 *
 * Note: stubs like this only get init past the *linker*. What init does after
 * that (mounting, properties, forking) is a separate question -- the probe
 * script reports exactly where it stops.
 */
#include <string>
#include <vector>

namespace android {
namespace base {

template <typename Separator>
std::string Join(const std::vector<std::string> &tokens, Separator separator);

template <>
std::string Join<char>(const std::vector<std::string> &tokens, char separator)
{
    std::string out;
    for (size_t i = 0; i < tokens.size(); i++) {
        if (i != 0) out += separator;
        out += tokens[i];
    }
    return out;
}

}  // namespace base
}  // namespace android
