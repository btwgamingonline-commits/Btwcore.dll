#include "common.hpp"
#include "container_storage.hpp"
#include "secret_memory.hpp"
#include <limits>
#include <cstring>
namespace app {
static uint16_t u16(const Bytes &b, size_t x) {
    require(x + 2 <= b.size(), "ZIP bounds");
    return uint16_t(b[x]) | (uint16_t(b[x + 1]) << 8);
}
static uint32_t u32(const Bytes &b, size_t x) {
    return uint32_t(u16(b, x)) | (uint32_t(u16(b, x + 2)) << 16);
}
static uint64_t u64(const Bytes &b, size_t x) {
    return uint64_t(u32(b, x)) | (uint64_t(u32(b, x + 4)) << 32);
}
static void w16(std::ostream &o, uint16_t v) {
    char b[2] = {char(v), char(v >> 8)};
    o.write(b, 2);
}
static void w32(std::ostream &o, uint32_t v) {
    w16(o, uint16_t(v));
    w16(o, uint16_t(v >> 16));
}
static void w64(std::ostream &o, uint64_t v) {
    w32(o, uint32_t(v));
    w32(o, uint32_t(v >> 32));
}
static void raw(std::ostream &o, const Bytes &b) {
    o.write(reinterpret_cast<const char *>(b.data()), b.size());
}
static Bytes extra(const Entry &e, bool big, bool offset) {
    std::ostringstream o(std::ios::binary);
    if (big || offset) {
        w16(o, 1);
        w16(o, (big ? 16 : 0) + (offset ? 8 : 0));
        if (big) {
            w64(o, e.size);
            w64(o, e.packed);
        }
        if (offset)
            w64(o, e.offset);
    }
    w16(o, 0x9901);
    w16(o, 7);
    w16(o, 2);
    o.put('A');
    o.put('E');
    o.put(3);
    w16(o, 0);
    return bytes(o.str());
}
void zipWrite(const fs::path &path, const std::vector<Source> &sources, const std::string &password, Progress progress) {
    uint64_t done = 0, total = 0;
    for (auto &s : sources) total += s.record.at("size").get<uint64_t>();
    if (progress) progress({"zip", "", 0, total});
    require(!fs::exists(path), "ZIP already exists");
    std::ofstream out(path, std::ios::binary);
    require(bool(out), "Cannot create ZIP");
    std::vector<Entry> entries;
    for (auto &s : sources) {
        Entry e{safe(s.record.at("path")), s.record.at("size"), 0, static_cast<uint64_t>(out.tellp())};
        require(e.size <= (uint64_t(1) << 40), "ZIP file size limit");
        e.packed = e.size + 28;
        bool big = e.packed >= UINT32_MAX;
        Bytes x = extra(e, big, false);
        require(e.name.size() < 16384, "ZIP name length");
        w32(out, 0x04034b50);
        w16(out, 51);
        w16(out, 0x801);
        w16(out, 99);
        w32(out, 0);
        w32(out, 0);
        w32(out, big ? UINT32_MAX : static_cast<uint32_t>(e.packed));
        w32(out, big ? UINT32_MAX : static_cast<uint32_t>(e.size));
        w16(out, e.name.size());
        w16(out, x.size());
        out.write(e.name.data(), e.name.size());
        raw(out, x);
        auto salt = btw::randomBytes(16), keys = derive(password, salt);
        raw(out, salt);
        out.write(reinterpret_cast<const char *>(keys.data() + 64), 2);
        Counter ctr(Bytes(keys.begin(), keys.begin() + 32));
        Digest mac(true, Bytes(keys.begin() + 32, keys.begin() + 64));
        auto input = s.open();
        std::array<unsigned char, 65536>b;
        uint64_t left = e.size;
        while (left) {
            size_t n = static_cast<size_t>(std::min<uint64_t>(left, b.size()));
            require(bool(input->read(reinterpret_cast<char *>(b.data()), n)), "Source changed during ZIP");
            ctr.xorData(b.data(), n);
            mac.add(b.data(), n);
            out.write(reinterpret_cast<char *>(b.data()), n);
            require(bool(out), "ZIP disk full");
            left -= n;
            done += n;
            if (progress) progress({"zip", e.name, done, total});
        }
        require(input->get() == std::char_traits<char>::eof(), "Source grew during ZIP");
        auto tag = mac.finish();
        out.write(reinterpret_cast<char *>(tag.data()), 10);
        btw::erase(keys.data(), keys.size());
        entries.push_back(e);
    }
    uint64_t central = static_cast<uint64_t>(out.tellp());
    for (auto &e : entries) {
        bool big = e.packed >= UINT32_MAX, large = e.offset >= UINT32_MAX;
        auto x = extra(e, big, large);
        w32(out, 0x02014b50);
        w16(out, 51);
        w16(out, 51);
        w16(out, 0x801);
        w16(out, 99);
        w32(out, 0);
        w32(out, 0);
        w32(out, big ? UINT32_MAX : static_cast<uint32_t>(e.packed));
        w32(out, big ? UINT32_MAX : static_cast<uint32_t>(e.size));
        w16(out, e.name.size());
        w16(out, x.size());
        w16(out, 0);
        w16(out, 0);
        w16(out, 0);
        w32(out, 0x20);
        w32(out, large ? UINT32_MAX : static_cast<uint32_t>(e.offset));
        out.write(e.name.data(), e.name.size());
        raw(out, x);
    }
    uint64_t centralSize = static_cast<uint64_t>(out.tellp()) - central;
    bool big = entries.size() >= 65535 || central >= UINT32_MAX || centralSize >= UINT32_MAX;
    if (big) {
        uint64_t end = static_cast<uint64_t>(out.tellp());
        w32(out, 0x06064b50);
        w64(out, 44);
        w16(out, 51);
        w16(out, 45);
        w32(out, 0);
        w32(out, 0);
        w64(out, entries.size());
        w64(out, entries.size());
        w64(out, centralSize);
        w64(out, central);
        w32(out, 0x07064b50);
        w32(out, 0);
        w64(out, end);
        w32(out, 1);
    }
    w32(out, 0x06054b50);
    w32(out, 0);
    w16(out, big ? 65535 : static_cast<uint16_t>(entries.size()));
    w16(out, big ? 65535 : static_cast<uint16_t>(entries.size()));
    w32(out, big ? UINT32_MAX : static_cast<uint32_t>(centralSize));
    w32(out, big ? UINT32_MAX : static_cast<uint32_t>(central));
    w16(out, 0);
    out.flush();
    require(bool(out), "Cannot flush ZIP");
}
Zip::Zip(const fs::path &p):Zip(openContainerPath(p,false)){}
Zip::Zip(std::shared_ptr<ContainerStorage>s):storage_(std::move(s)){
    index();
}
Bytes Zip::at(uint64_t offset, size_t length) {
    uint64_t size = storage_->size();
    require(offset <= size && length <= size - offset, "ZIP file bounds");
    return storage_->read(offset,length);
}
void Zip::index() {
    uint64_t length = storage_->size();
    require(length >= 22, "Invalid ZIP");
    auto tail = at(length - std::min<uint64_t>(65557, length), static_cast<size_t>(std::min<uint64_t>(65557, length)));
    size_t end = SIZE_MAX;
    for (size_t x = tail.size() - 22;; --x) {
        if (u32(tail, x) == 0x06054b50 && x + 22 + u16(tail, x + 20) == tail.size()) {
            end = x;
            break;
        }
        if (x == 0)
            break;
    }
    require(end != SIZE_MAX && u16(tail, end + 4) == 0 && u16(tail, end + 6) == 0, "ZIP EOCD/multi-disk");
    uint64_t absolute = length - tail.size() + end, count = u16(tail, end + 10), centralSize = u32(tail, end + 12),
             central = u32(tail, end + 16);
    if (count == 65535 || centralSize == UINT32_MAX || central == UINT32_MAX) {
        auto loc = at(absolute - 20, 20);
        require(u32(loc, 0) == 0x07064b50 && u32(loc, 4) == 0 && u32(loc, 16) == 1, "ZIP64 locator");
        auto z = at(u64(loc, 8), 56);
        require(u32(z, 0) == 0x06064b50 && u64(z, 4) == 44 && u32(z, 16) == 0 && u32(z, 20) == 0
                && u64(z, 24) == u64(z, 32), "ZIP64 EOCD");
        count = u64(z, 32);
        centralSize = u64(z, 40);
        central = u64(z, 48);
    } else
        require(u16(tail, end + 8) == count, "ZIP count mismatch");
    require(count <= 1000000 && central <= absolute && centralSize <= absolute - central, "ZIP central bounds");
    uint64_t pos = central;
    std::set<std::string> names;
    std::vector<std::pair<uint64_t, uint64_t>> ranges;
    for (uint64_t n = 0; n < count; n++) {
        auto h = at(pos, 46);
        require(u32(h, 0) == 0x02014b50 && u16(h, 8) == 0x801 && u16(h, 10) == 99 && u16(h, 34) == 0
                && ((u32(h, 38) >> 16) & 0xf000) != 0xa000, "Only UTF-8 regular AES-256 STORE entries supported");
        size_t nameSize = u16(h, 28), extraSize = u16(h, 30), comment = u16(h, 32);
        require(nameSize > 0 && nameSize < 16384, "ZIP path length");
        auto rawName = text(at(pos + 46, nameSize));
        auto name = safe(rawName);
        require(name == rawName && names.insert(lower(name)).second, "Unsafe/duplicate ZIP path");
        auto x = at(pos + 46 + nameSize, extraSize);
        uint64_t unpacked = u32(h, 24), packed = u32(h, 20), offset = u32(h, 42);
        bool aes = false, z64 = false;
        for (size_t p = 0; p < x.size();) {
            require(x.size() - p >= 4, "ZIP extra header");
            uint16_t id = u16(x, p), size = u16(x, p + 2);
            p += 4;
            require(size <= x.size() - p, "ZIP extra bounds");
            if (id == 0x9901) {
                require(!aes && size == 7 && u16(x, p) == 2 && x[p + 2] == 'A' && x[p + 3] == 'E' && x[p + 4] == 3
                        && u16(x, p + 5) == 0, "Unsupported AES variant");
                aes = true;
            }
            if (id == 1) {
                require(!z64, "Duplicate ZIP64 extra");
                z64 = true;
                size_t z = p;
                auto take = [&]() {
                    require(z + 8 <= p + size, "Truncated ZIP64 extra");
                    uint64_t v = u64(x, z);
                    z += 8;
                    return v;
                };
                if (unpacked == UINT32_MAX)
                    unpacked = take();
                if (packed == UINT32_MAX)
                    packed = take();
                if (offset == UINT32_MAX)
                    offset = take();
            }
            p += size;
        }
        require(aes && unpacked <= (uint64_t(1) << 40) && packed == unpacked + 28 && offset <= central
                && central - offset >= 30, "Invalid ZIP entry sizes");
        auto local = at(offset, 30);
        require(u32(local, 0) == 0x04034b50 && u16(local, 6) == 0x801 && u16(local, 8) == 99 && u16(local, 26) == nameSize
                && text(at(offset + 30, nameSize)) == name, "ZIP local mismatch");
        uint64_t data = offset + 30 + nameSize + u16(local, 28);
        require(data <= central && packed <= central - data, "ZIP payload bounds");
        entries.emplace(name, Entry{name, unpacked, packed, offset});
        ranges.emplace_back(offset, data + packed);
        pos += 46 + nameSize + extraSize + comment;
        require(pos <= central + centralSize, "ZIP central entry bounds");
    }
    require(pos == central + centralSize, "ZIP central size");
    std::sort(ranges.begin(), ranges.end());
    uint64_t previous = 0;
    for (auto &r : ranges) {
        require(r.first >= previous, "Overlapping ZIP entries");
        previous = r.second;
    }
}
void Zip::extract(const Entry &e, const std::string &pass, std::ostream *out, const std::string &expected, Progress progress) {
    require(expected.size() == 64, "Signed resource SHA-256 is required");
    extractImpl(e, pass, out, expected, progress);
}
Bytes Zip::readMetadata(const std::string &name, const std::string &pass, uint64_t maximum,Progress progress) {
    auto found = entries.find(name);
    require(found != entries.end(), "В ZIP нет подписанного описания обновления. Создайте пакет Google Drive новым упаковщиком.");
    require(found->second.size <= maximum, "Update metadata exceeds limit");
    std::ostringstream output(std::ios::binary);
    extractImpl(found->second, pass, &output, std::nullopt, progress);
    return bytes(output.str());
}
void Zip::extractImpl(const Entry &e, const std::string &pass, std::ostream *out, const std::optional<std::string> &expected, Progress progress) {
    auto h = at(e.offset, 30);
    uint64_t offset = e.offset + 30 + u16(h, 26) + u16(h, 28);
    auto salt = at(offset, 16), verify = at(offset + 16, 2), keys = derive(pass, salt);
    SecretScope<Bytes>wipeKeys(keys);
    require(keys[64] == verify[0] && keys[65] == verify[1], "Wrong ZIP password");
    Counter ctr(Bytes(keys.begin(), keys.begin() + 32));
    Digest mac(true, Bytes(keys.begin() + 32, keys.begin() + 64)), hash;
    std::array<unsigned char, 65536>b;
    SecretScope<decltype(b)>wipeBuffer(b);
    uint64_t left = e.size;
    while (left) {
        size_t n = static_cast<size_t>(std::min<uint64_t>(left, b.size()));
        auto bytes=at(offset+18+e.size-left,n);
        std::copy(bytes.begin(),bytes.end(),b.begin());
        mac.add(b.data(), n);
        ctr.xorData(b.data(), n);
        hash.add(b.data(), n);
        if (out) {
            out->write(reinterpret_cast<char *>(b.data()), n);
            require(bool(*out), "Cannot write resource");
        }
        left -= n;
        if (progress) progress({"zip-read", e.name, e.size - left, e.size});
    }
    auto calculated = mac.finish(), tag = at(offset + 18 + e.size, 10);
    unsigned diff = 0;
    for (int i = 0; i < 10; i++)
        diff |= tag[i] ^ calculated[i];
    auto digest = hex(hash.finish());
    require(diff == 0 && (!expected || lower(digest) == lower(*expected)), "ZIP MAC/resource SHA-256 mismatch");
    btw::erase(keys.data(), keys.size());
    btw::erase(b.data(), b.size());
}
}
