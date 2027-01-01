#include "DmxSocket.h"
#include "../core/Language.h"
#include "../core/OwnSocket.h"

#include <algorithm>
#include <charconv>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <future>
#include <mutex>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
#  include <iphlpapi.h>
#  pragma comment(lib, "ws2_32.lib")
#  pragma comment(lib, "iphlpapi.lib")
#else
#  include <arpa/inet.h>
#  include <cerrno>
#  include <fcntl.h>
#  include <ifaddrs.h>
#  include <net/if.h>
#  include <netinet/in.h>
#  include <netpacket/packet.h>
#  include <poll.h>
#  include <sys/socket.h>
#  include <sys/un.h>
#  include <unistd.h>
#endif

namespace bbfx::light {

// ── Ce qui diffère d'un système à l'autre ──

namespace {

#ifdef _WIN32
using Native = SOCKET;
using Length = int;
int lastError() { return WSAGetLastError(); }
bool isQuiet(int error) { return error == WSAEWOULDBLOCK || error == WSAECONNRESET || error == WSAENETRESET; }
std::string errorText(int error) {
    char text[256] = {};
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, static_cast<DWORD>(error), 0, text, sizeof(text), nullptr);
    std::string line = text;
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == '.' || line.back() == ' ')) line.pop_back();
    return line.empty() ? "error " + std::to_string(error) : line;
}
void start() {
    static const bool once = [] { WSADATA data; return WSAStartup(MAKEWORD(2, 2), &data) == 0; }();
    (void)once;
}
void prepare(Native s) {
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
    // Sans ceci, un envoi vers un port fermé fait échouer les lectures suivantes.
    BOOL reset = FALSE;
    DWORD got = 0;
    WSAIoctl(s, _WSAIOW(IOC_VENDOR, 12), &reset, sizeof(reset), nullptr, 0, &got, nullptr, nullptr);
}
#else
using Native = int;
using Length = socklen_t;
int lastError() { return errno; }
bool isQuiet(int error) { return error == EAGAIN || error == EWOULDBLOCK || error == EINTR || error == ECONNREFUSED; }
std::string errorText(int error) { return std::strerror(error); }
void start() {}
void prepare(Native s) { ::fcntl(s, F_SETFL, ::fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif

sockaddr_in addressOf(const Endpoint& to) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(to.port);
    address.sin_addr.s_addr = htonl(to.ip);
    return address;
}

template <class T> bool option(Native s, int level, int name, const T& value) {
    return ::setsockopt(s, level, name, reinterpret_cast<const char*>(&value), static_cast<Length>(sizeof(value))) == 0;
}

} // namespace

static std::vector<NetworkCard> readCards() {
    std::vector<NetworkCard> known;
    start();
#ifdef _WIN32
    ULONG size = 32 * 1024;
    std::vector<unsigned char> room;
    ULONG result = ERROR_BUFFER_OVERFLOW;
    for (int i = 0; i < 4 && result == ERROR_BUFFER_OVERFLOW; ++i) {
        room.resize(size);
        result = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr,
                                      reinterpret_cast<IP_ADAPTER_ADDRESSES*>(room.data()), &size);
    }
    if (result != NO_ERROR) return known;
    for (const auto* one = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(room.data()); one; one = one->Next) {
        if (one->OperStatus != IfOperStatusUp || one->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (const auto* at = one->FirstUnicastAddress; at; at = at->Next) {
            NetworkCard card;
            char name[256] = {};
            WideCharToMultiByte(CP_UTF8, 0, one->FriendlyName, -1, name, sizeof(name) - 1, nullptr, nullptr);
            card.name = name;
            card.ip = ntohl(reinterpret_cast<const sockaddr_in*>(at->Address.lpSockaddr)->sin_addr.s_addr);
            const int bits = std::min<int>(at->OnLinkPrefixLength, 32);
            card.mask = bits ? 0xFFFFFFFFu << (32 - bits) : 0;
            std::copy_n(one->PhysicalAddress, std::min<std::size_t>(one->PhysicalAddressLength, 6), card.mac.begin());
            card.wireless = one->IfType == IF_TYPE_IEEE80211;
            known.push_back(std::move(card));
        }
    }
#else
    ifaddrs* list = nullptr;
    if (::getifaddrs(&list) != 0) return known;
    for (const auto* one = list; one; one = one->ifa_next) {
        if (!one->ifa_addr || one->ifa_addr->sa_family != AF_INET || !(one->ifa_flags & IFF_UP) || (one->ifa_flags & IFF_LOOPBACK)) continue;
        NetworkCard card;
        card.name = one->ifa_name;
        card.ip = ntohl(reinterpret_cast<const sockaddr_in*>(one->ifa_addr)->sin_addr.s_addr);
        card.mask = one->ifa_netmask ? ntohl(reinterpret_cast<const sockaddr_in*>(one->ifa_netmask)->sin_addr.s_addr) : 0;
        card.wireless = card.name.rfind("wl", 0) == 0;
        for (const auto* other = list; other; other = other->ifa_next)
            if (other->ifa_addr && other->ifa_addr->sa_family == AF_PACKET && card.name == other->ifa_name)
                std::copy_n(reinterpret_cast<const sockaddr_ll*>(other->ifa_addr)->sll_addr, 6, card.mac.begin());
        known.push_back(std::move(card));
    }
    ::freeifaddrs(list);
#endif
    return known;
}

std::vector<NetworkCard> networkCards() {
    struct Cards {
        std::mutex guard;
        std::vector<NetworkCard> known;
        std::future<std::vector<NetworkCard>> reading;
        std::chrono::steady_clock::time_point next;
        bool read = false;
    };
    static auto& cards = *new Cards;            // jamais détruit : l'adieu de la fermeture les lit encore
    const std::lock_guard lock(cards.guard);
    const auto now = std::chrono::steady_clock::now();
    if (!cards.reading.valid() && now >= cards.next) {
        cards.next = now + std::chrono::seconds(5);
        cards.reading = std::async(std::launch::async, &readCards);
    }
    if (cards.reading.valid() && (!cards.read || cards.reading.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
        cards.known = cards.reading.get();
        cards.read = true;
    }
    return cards.known;
}

int programRank() {
    // Une place se rend d'elle-même quand le programme finit, même brutalement.
    static const int rank = [] {
        for (int i = 0; i < 16; ++i) {
#ifdef _WIN32
            const auto name = L"Local\\BBFx-source-" + std::to_wstring(i);
            const HANDLE place = CreateMutexW(nullptr, FALSE, name.c_str());
            if (place && GetLastError() != ERROR_ALREADY_EXISTS) return i;
            if (place) CloseHandle(place);
#else
            const int s = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
            sockaddr_un address{};
            address.sun_family = AF_UNIX;       // un nom qui commence par un zéro n'existe pas sur le disque
            const auto name = "bbfx-source-" + std::to_string(::getuid()) + "-" + std::to_string(i);
            std::copy(name.begin(), name.end(), address.sun_path + 1);
            if (s >= 0 && ::bind(s, reinterpret_cast<const sockaddr*>(&address), static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + 1 + name.size())) == 0) return i;
            if (s >= 0) ::close(s);
#endif
        }
        return 0;
    }();
    return rank;
}

std::string computerName() {
    start();
    char name[256] = {};
    return ::gethostname(name, sizeof(name) - 1) == 0 ? name : "";
}

bool DmxSocket::isTaken(std::uint16_t port) {
    start();
    const Native s = ownSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (static_cast<Handle>(s) == kNone) return false;
#ifdef _WIN32
    option(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#endif
    const auto address = addressOf({INADDR_ANY, port});
    const bool taken = ::bind(s, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0;
#ifdef _WIN32
    ::closesocket(s);
#else
    ::close(s);
#endif
    return taken;
}

bool DmxSocket::open(std::uint16_t port, std::uint32_t only) {
    if (isOpen()) return true;
    start();
    const Native s = ownSocket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    mHandle = static_cast<Handle>(s);
    if (!isOpen()) return fail("socket");
    prepare(s);
    option(s, SOL_SOCKET, SO_BROADCAST, 1);
    option(s, SOL_SOCKET, SO_RCVBUF, 1 << 20);      // cent univers peuvent arriver ou partir d'un coup
    option(s, SOL_SOCKET, SO_SNDBUF, 1 << 20);
    option(s, IPPROTO_IP, IP_MULTICAST_TTL, 20);
    if (port) {
        option(s, SOL_SOCKET, SO_REUSEADDR, 1);
        const auto address = addressOf({only, port});
        if (::bind(s, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
            fail("bind");
            close();
            return false;
        }
    }
    mError.clear();
    return true;
}

void DmxSocket::close() {
    if (!isOpen()) return;
#ifdef _WIN32
    ::closesocket(static_cast<Native>(mHandle));
#else
    ::close(static_cast<Native>(mHandle));
#endif
    mHandle = kNone;
    mCard = 0;
}

bool DmxSocket::fail(const char*) {
    mError = errorText(lastError());
    return false;
}

std::atomic<std::uint32_t> DmxSocket::sWentOut{0};

bool DmxSocket::send(const Endpoint& to, const void* data, std::size_t size, std::uint32_t card) {
    if (!isOpen()) return false;
    if (!to.isHere() && !(to.isGroup() && Endpoint{card, 0}.isHere())) sWentOut = to.ip;       // un envoi groupé reste ici quand il part par la boucle locale
    const Native s = static_cast<Native>(mHandle);
    if (to.isGroup() && card != mCard) {
        in_addr through{};
        through.s_addr = htonl(card);
        if (!option(s, IPPROTO_IP, IP_MULTICAST_IF, through)) return fail("multicast");
        mCard = card;
    }
    const auto address = addressOf(to);
    if (::sendto(s, static_cast<const char*>(data), static_cast<Length>(size), 0, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) >= 0) {
        mError.clear();
        return true;
    }
    if (isQuiet(lastError())) return true;          // un paquet perdu : le suivant le remplace
    return fail("sendto");
}

int DmxSocket::receive(void* data, std::size_t size, Endpoint& from) {
    if (!isOpen()) return -1;
    sockaddr_in address{};
    Length length = sizeof(address);
    const auto got = ::recvfrom(static_cast<Native>(mHandle), static_cast<char*>(data), static_cast<Length>(size), 0, reinterpret_cast<sockaddr*>(&address), &length);
    if (got < 0) {
        if (!isQuiet(lastError())) fail("recvfrom");
        return -1;
    }
    from = {ntohl(address.sin_addr.s_addr), ntohs(address.sin_port)};
    return static_cast<int>(got);
}

bool DmxSocket::join(std::uint32_t group, std::uint32_t card, bool on) {
    if (!isOpen()) return false;
    ip_mreq wanted{};
    wanted.imr_multiaddr.s_addr = htonl(group);
    wanted.imr_interface.s_addr = htonl(card);
    return option(static_cast<Native>(mHandle), IPPROTO_IP, on ? IP_ADD_MEMBERSHIP : IP_DROP_MEMBERSHIP, wanted) || fail("join");
}

void DmxSocket::wait(std::initializer_list<const DmxSocket*> sockets, int milliseconds) {
#ifdef _WIN32
    WSAPOLLFD list[8] = {};
#else
    pollfd list[8] = {};
#endif
    unsigned count = 0;
    for (const auto* one : sockets)
        if (one->isOpen() && count < 8) {
            list[count].fd = static_cast<Native>(one->mHandle);
            list[count++].events = POLLIN;
        }
    if (!count) return pauseBare(milliseconds);
#ifdef _WIN32
    const int result = WSAPoll(list, count, milliseconds);
#else
    const int result = ::poll(list, count, milliseconds);
#endif
    if (result < 0) pauseBare(std::min(milliseconds, 20));      // une erreur qui dure ne doit pas occuper un cœur
}

void DmxSocket::sendBare(Handle handle, const Endpoint& to, const void* data, std::size_t size) noexcept {
    const auto address = addressOf(to);
    (void)!::sendto(static_cast<Native>(handle), static_cast<const char*>(data), static_cast<Length>(size), 0, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
}

void DmxSocket::pauseBare(int milliseconds) noexcept {
#ifdef _WIN32
    ::Sleep(static_cast<DWORD>(milliseconds));
#else
    ::poll(nullptr, 0, milliseconds);
#endif
}

// ── Adresses ──

static std::atomic<std::uint16_t>& movedPort() {
    static std::atomic<std::uint16_t> port = [] {
        const char* said = std::getenv("BBFX_DMX_PORT");
        return static_cast<std::uint16_t>(said ? std::strtoul(said, nullptr, 10) : 0);
    }();
    return port;
}

std::uint16_t usualPort(bool sacn) {
    const std::uint16_t moved = movedPort();
    return moved ? static_cast<std::uint16_t>(moved + (sacn ? 1 : 0)) : sacn ? 5568 : 6454;
}

void setUsualPort(std::uint16_t artnet) { movedPort() = artnet; }

std::string Endpoint::address() const {
    std::string text;
    for (int shift = 24; shift >= 0; shift -= 8) text += (text.empty() ? "" : ".") + std::to_string((ip >> shift) & 0xFF);
    return text;
}

std::optional<Endpoint> readEndpoint(const std::string& text, std::uint16_t port) {
    const char* at = text.data();
    const char* end = at + text.size();
    while (at < end && *at == ' ') ++at;
    while (end > at && end[-1] == ' ') --end;
    Endpoint found{0, port};
    if (end - at == 9 && std::equal(at, end, "localhost")) return Endpoint{0x7F000001u, port};
    const auto number = [&](unsigned most, unsigned& value) {
        const auto [next, error] = std::from_chars(at, end, value);
        if (error != std::errc() || value > most) return false;
        at = next;
        return true;
    };
    for (int i = 0; i < 4; ++i) {
        unsigned part = 0;
        if ((i && (at == end || *at++ != '.')) || !number(255, part)) return std::nullopt;
        found.ip = found.ip << 8 | part;
    }
    if (at < end && *at == ':') {
        unsigned chosen = 0;
        if (!number((++at, 65535), chosen) || !chosen) return std::nullopt;
        found.port = static_cast<std::uint16_t>(chosen);
    }
    if (at != end || found.ip == 0) return std::nullopt;
    return found;
}

const char* const kToAll = trLater("This address reaches every device of the network: give the one of the box");

bool isBroadcast(std::uint32_t ip) {
    if (ip == 0xFFFFFFFFu || ip == 0x02FFFFFFu || ip == 0x0AFFFFFFu || ip == 0x7FFFFFFFu) return true;       // générale, les deux d'Art-Net, celle de ce PC
    const auto cards = networkCards();
    return std::any_of(cards.begin(), cards.end(), [&](const NetworkCard& card) { return card.mask && ~card.mask && card.broadcast() == ip; });
}

bool isNear(std::uint32_t ip, const std::vector<NetworkCard>& cards) {
    return std::any_of(cards.begin(), cards.end(), [&](const NetworkCard& card) { return card.mask && card.reaches(ip); });
}

} // namespace bbfx::light
