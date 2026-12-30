#pragma once
#include <plugin.h>
#include "CRGBA.h"
#include "CRect.h"
#include "CFont.h"
#include "common.h"
#include "Events.h"
#include "extensions/Paths.h"
#include <d3d9.h>
#include <d3dx9core.h>
#include <d3dx9math.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cctype>
#include <algorithm>
#include <atomic>
#include <wininet.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "wininet.lib")

namespace sa_ui {
namespace platform {

enum class GameFontStyle {
    Gothic,
    Subtitle,
    Menu,
    Pricedown
};

enum eFontAlign {
    ALIGN_LEFT    = DT_LEFT,
    ALIGN_CENTER  = DT_CENTER,
    ALIGN_RIGHT   = DT_RIGHT,
    ALIGN_VCENTER = DT_VCENTER | DT_SINGLELINE
};

struct FontDef {
    std::string id;
    std::string filePath;
    std::string faceName;
    int height{16};
    int weight{FW_NORMAL};
    bool italic{false};
    bool isGoogleFamily{false};
    std::string googleKey;
    int oversample{1};
    ID3DXFont* pD3dFont{nullptr};
    bool isCustomFile{false};
};

struct GoogleFontRequest {
    int weight{400};
    bool italic{false};
};

class FontManager {
private:
    static inline std::unordered_map<std::string, FontDef> m_fonts;
    static inline std::string m_defaultFontId = "";
    static inline bool m_initialized = false;

    static IDirect3DDevice9* GetDevice() {
        return reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
    }

    // Supersampled text: fonts are created at 2x height and drawn through a
    // shared ID3DXSprite scaled 0.5x with bilinear filtering. That downsamples
    // the ClearType glyph atlas (effectively 2x2 SSAA) so D3DX text reads as
    // smoothly as native textured CFont glyphs instead of showing 1px steps.
    static inline ID3DXSprite* m_textSprite = nullptr;
    static inline bool m_textSpriteUnavailable = false;

    static ID3DXSprite* EnsureTextSprite() {
        if (m_textSprite) return m_textSprite;
        if (m_textSpriteUnavailable) return nullptr;
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return nullptr;
        if (FAILED(D3DXCreateSprite(dev, &m_textSprite)) || !m_textSprite) {
            m_textSprite = nullptr;
            m_textSpriteUnavailable = true;
        }
        return m_textSprite;
    }

    // Create the ID3DXFont asset at oversampled height when the sprite path is
    // available. D3DX9 only produces antialiased glyph atlases with
    // CLEARTYPE_QUALITY; ANTIALIASED_QUALITY falls back to monochrome glyphs.
    static ID3DXFont* CreateFontResource(int height, int weight, bool italic, const std::string& faceName, int* outOversample = nullptr) {
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return nullptr;
        const int ov = EnsureTextSprite() ? 2 : 1;
        if (outOversample) *outOversample = ov;
        const int renderHeight = height * ov;
        ID3DXFont* pFont = nullptr;
        const BOOL d3dItalic = italic ? TRUE : FALSE;
        HRESULT hr = D3DXCreateFontA(
            dev, renderHeight, 0, weight, 1, d3dItalic, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            faceName.c_str(), &pFont);
        if (FAILED(hr) || !pFont) {
            hr = D3DXCreateFontA(
                dev, renderHeight, 0, weight, 1, d3dItalic, DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                faceName.c_str(), &pFont);
        }
        if (FAILED(hr) || !pFont) return nullptr;
        return pFont;
    }

    // Draw ANSI text through a FontDef (supersampled via the shared sprite when ov > 1).
    static bool BeginTextSprite(int ov) {
        if (ov <= 1 || !EnsureTextSprite()) return false;
        D3DXMATRIX mat;
        D3DXMatrixScaling(&mat, 1.0f / static_cast<float>(ov), 1.0f / static_cast<float>(ov), 1.0f);
        if (FAILED(m_textSprite->Begin(D3DXSPRITE_ALPHABLEND))) return false;
        m_textSprite->SetTransform(&mat);
        return true;
    }

    static void EndTextSprite() {
        if (m_textSprite) m_textSprite->End();
    }

    static void DrawFontA(FontDef* f, const char* text, CRect rect, DWORD flags, D3DCOLOR color) {
        if (!f || !f->pD3dFont) return;
        const int ov = f->oversample > 1 ? f->oversample : 1;
        RECT baseRc = {
            static_cast<LONG>(std::lround(rect.left)),
            static_cast<LONG>(std::lround(rect.top)),
            static_cast<LONG>(std::lround(rect.right)),
            static_cast<LONG>(std::lround(rect.bottom))
        };
        if (ov > 1) {
            if (!BeginTextSprite(ov)) return;
            RECT rc = { baseRc.left * ov, baseRc.top * ov, baseRc.right * ov, baseRc.bottom * ov };
            f->pD3dFont->DrawTextA(m_textSprite, text, -1, &rc, flags, color);
            EndTextSprite();
            return;
        }
        f->pD3dFont->DrawTextA(nullptr, text, -1, &baseRc, flags, color);
    }

    // -----------------------------------------------------------------
    // Google Fonts (github.com/google/fonts ofl/<slug>) support.
    // Families are fetched from a pinned commit, cached under
    // %LOCALAPPDATA%\sa_ui\fonts\google\<slug>, and registered privately.
    // -----------------------------------------------------------------
    static constexpr const char* kGoogleFontsCommit = "d50d12f162efc7bde4ce60f64b03949c56c9f317";
    static constexpr const char* kSspCommit = "f3f3d547cd8c4f7963bcd4dc1965ba564b281ef7";

    struct GoogleFaceDef {
        int weight{400};
        bool italic{false};
        std::string faceName;
        int gdiWeight{FW_NORMAL};
        bool gdiItalic{false};
        bool variable{false};
    };

    struct GoogleMetaFace {
        std::string filename;
        int weight{400};
        bool italic{false};
    };

    struct GoogleJob {
        std::string slug;
        std::string fontId;
        std::string commit;
        std::string faceOverride;
        std::vector<GoogleFontRequest> requests;
        int height{16};
        std::string cacheDir;
        std::atomic<int> state{0}; // 0 idle, 1 downloading, 2 ready, 3 failed
        std::atomic<bool> cancel{false};
        HANDLE thread{nullptr};
        bool applied{false};
        std::vector<GoogleFaceDef> faces;
        int baseWeight{400};
        bool baseItalic{false};
        std::vector<std::string> files;
    };

    static inline std::vector<std::shared_ptr<GoogleJob>> m_googleJobs;
    static inline std::unordered_map<std::string, std::vector<GoogleFaceDef>> m_googleFaces;
    static inline std::vector<std::string> m_googleRegisteredFiles;

    static bool IsValidSlug(const std::string& slug) {
        if (slug.empty() || slug.size() > 64) return false;
        for (char c : slug) {
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '+')) {
                return false;
            }
        }
        return true;
    }

    static bool IsValidCommit(const std::string& commit) {
        if (commit.empty() || commit.size() > 64) return false;
        if (commit == "." || commit == "..") return false;
        for (char c : commit) {
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-')) {
                return false;
            }
        }
        return true;
    }

    static bool IsValidFileName(const std::string& name) {
        if (name.empty() || name.size() > 128) return false;
        if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
            name.find(':') != std::string::npos || name.find("..") != std::string::npos) {
            return false;
        }
        return true;
    }

    static std::string UrlEncode(const std::string& s) {
        static const char* hex = "0123456789ABCDEF";
        std::string out;
        for (unsigned char c : s) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                c == '-' || c == '_' || c == '.' || c == '~') {
                out += static_cast<char>(c);
            } else {
                out += '%';
                out += hex[c >> 4];
                out += hex[c & 0xF];
            }
        }
        return out;
    }

    static std::string GoogleCacheRoot() {
        char base[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
        if (n > 0 && n < MAX_PATH) {
            return std::string(base) + "\\sa_ui\\fonts\\google";
        }
        char tmp[MAX_PATH] = {};
        GetTempPathA(MAX_PATH, tmp);
        return std::string(tmp) + "sa_ui\\fonts\\google";
    }

    static void EnsureDirectory(const std::string& path) {
        std::string cur;
        for (size_t i = 0; i < path.size(); ++i) {
            cur += path[i];
            if (path[i] == '\\' || path[i] == '/') {
                if (cur.size() > 3) CreateDirectoryA(cur.c_str(), nullptr);
            }
        }
        CreateDirectoryA(path.c_str(), nullptr);
    }

    static bool IsCachedFile(const std::string& path) {
        WIN32_FILE_ATTRIBUTE_DATA data{};
        if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data)) return false;
        return data.nFileSizeLow >= 4096;
    }

    static bool ReadFileBytes(const std::string& path, std::vector<unsigned char>& out) {
        FILE* f = nullptr;
        fopen_s(&f, path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (size <= 0 || size > 32 * 1024 * 1024) {
            fclose(f);
            return false;
        }
        out.resize(static_cast<size_t>(size));
        const size_t got = fread(out.data(), 1, out.size(), f);
        fclose(f);
        out.resize(got);
        return got == static_cast<size_t>(size);
    }

    static bool DownloadUrlToFile(const std::string& url, const std::string& destPath, const std::atomic<bool>* cancel = nullptr) {
        HINTERNET hNet = InternetOpenA("sa_ui/1.0", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0);
        if (!hNet) return false;
        DWORD timeout = 8000;
        InternetSetOptionA(hNet, INTERNET_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionA(hNet, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
        InternetSetOptionA(hNet, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
        HINTERNET hUrl = InternetOpenUrlA(hNet, url.c_str(), nullptr, 0,
            INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
        if (!hUrl) {
            InternetCloseHandle(hNet);
            return false;
        }
        DWORD status = 0;
        DWORD statusSize = sizeof(status);
        if (!HttpQueryInfoA(hUrl, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status, &statusSize, nullptr) ||
            status != 200) {
            InternetCloseHandle(hUrl);
            InternetCloseHandle(hNet);
            return false;
        }
        const std::string tmpPath = destPath + ".part";
        FILE* f = nullptr;
        fopen_s(&f, tmpPath.c_str(), "wb");
        if (!f) {
            InternetCloseHandle(hUrl);
            InternetCloseHandle(hNet);
            return false;
        }
        bool ok = true;
        size_t total = 0;
        char buf[8192];
        while (true) {
            if (cancel && cancel->load()) {
                ok = false;
                break;
            }
            DWORD got = 0;
            if (!InternetReadFile(hUrl, buf, static_cast<DWORD>(sizeof(buf)), &got)) {
                ok = false;
                break;
            }
            if (got == 0) break;
            if (fwrite(buf, 1, got, f) != got) {
                ok = false;
                break;
            }
            total += got;
            if (total > 16u * 1024u * 1024u) {
                ok = false;
                break;
            }
        }
        fclose(f);
        InternetCloseHandle(hUrl);
        InternetCloseHandle(hNet);
        if (!ok || total < 16) {
            DeleteFileA(tmpPath.c_str());
            return false;
        }
        if (!MoveFileExA(tmpPath.c_str(), destPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileA(tmpPath.c_str());
            return false;
        }
        return true;
    }

    static unsigned short BeU16(const std::vector<unsigned char>& d, size_t off) {
        return static_cast<unsigned short>((static_cast<unsigned short>(d[off]) << 8) | d[off + 1]);
    }

    static unsigned long BeU32(const std::vector<unsigned char>& d, size_t off) {
        return (static_cast<unsigned long>(d[off]) << 24) |
               (static_cast<unsigned long>(d[off + 1]) << 16) |
               (static_cast<unsigned long>(d[off + 2]) << 8) |
               static_cast<unsigned long>(d[off + 3]);
    }

    static std::string Utf16BeToAnsi(const std::vector<unsigned char>& d, size_t off, size_t len) {
        std::wstring w;
        w.reserve(len / 2);
        for (size_t i = 0; i + 1 < len; i += 2) {
            w.push_back(static_cast<wchar_t>(BeU16(d, off + i)));
        }
        if (w.empty()) return {};
        const int need = WideCharToMultiByte(CP_ACP, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        if (need <= 0) return {};
        std::string out(static_cast<size_t>(need), '\0');
        WideCharToMultiByte(CP_ACP, 0, w.data(), static_cast<int>(w.size()), &out[0], need, nullptr, nullptr);
        return out;
    }

    // Reads the legacy GDI family (nameID 1) and subfamily (nameID 2) from a TTF/OTF.
    static bool ReadTtfFamilyNames(const std::string& path, std::string& family, std::string& subfamily) {
        std::vector<unsigned char> d;
        if (!ReadFileBytes(path, d) || d.size() < 12) return false;
        const bool sfnt = (d[0] == 0x00 && d[1] == 0x01 && d[2] == 0x00 && d[3] == 0x00) ||
            (d[0] == 'O' && d[1] == 'T' && d[2] == 'T' && d[3] == 'O') ||
            (d[0] == 't' && d[1] == 'r' && d[2] == 'u' && d[3] == 'e');
        if (!sfnt) return false;
        const unsigned short numTables = BeU16(d, 4);
        size_t nameOff = 0;
        for (unsigned short i = 0; i < numTables; ++i) {
            const size_t rec = 12 + static_cast<size_t>(i) * 16;
            if (rec + 16 > d.size()) break;
            if (d[rec] == 'n' && d[rec + 1] == 'a' && d[rec + 2] == 'm' && d[rec + 3] == 'e') {
                nameOff = static_cast<size_t>(BeU32(d, rec + 8));
                break;
            }
        }
        if (nameOff == 0 || nameOff + 6 > d.size()) return false;
        const unsigned short count = BeU16(d, nameOff + 2);
        const unsigned short stringOff = BeU16(d, nameOff + 4);
        const size_t strBase = nameOff + stringOff;
        int scoreFamily = -1;
        int scoreSubfamily = -1;
        for (unsigned short i = 0; i < count; ++i) {
            const size_t rec = nameOff + 6 + static_cast<size_t>(i) * 12;
            if (rec + 12 > d.size()) break;
            const unsigned short platform = BeU16(d, rec);
            const unsigned short language = BeU16(d, rec + 4);
            const unsigned short nameId = BeU16(d, rec + 6);
            const unsigned short len = BeU16(d, rec + 8);
            const unsigned short off = BeU16(d, rec + 10);
            if (nameId != 1 && nameId != 2) continue;
            if (platform != 3 && platform != 0) continue;
            if (strBase + off + len > d.size()) continue;
            const std::string s = Utf16BeToAnsi(d, strBase + off, len);
            if (s.empty()) continue;
            int score = 0;
            if (platform == 3) score = (language == 0x0409 || language == 0) ? 3 : 2;
            else score = 1;
            if (nameId == 1 && score > scoreFamily) { family = s; scoreFamily = score; }
            if (nameId == 2 && score > scoreSubfamily) { subfamily = s; scoreSubfamily = score; }
        }
        return scoreFamily >= 0;
    }

    static void GdiStyleFromSubfamily(const std::string& subfamily, int& gdiWeight, bool& gdiItalic) {
        std::string s;
        for (char c : subfamily) s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        gdiItalic = s.find("italic") != std::string::npos || s.find("oblique") != std::string::npos;
        gdiWeight = FW_NORMAL;
        if (s.find("thin") != std::string::npos) gdiWeight = 100;
        else if (s.find("extralight") != std::string::npos || s.find("ultralight") != std::string::npos) gdiWeight = 200;
        else if (s.find("semibold") != std::string::npos || s.find("demibold") != std::string::npos) gdiWeight = 600;
        else if (s.find("extrabold") != std::string::npos || s.find("ultrabold") != std::string::npos) gdiWeight = 800;
        else if (s.find("black") != std::string::npos || s.find("heavy") != std::string::npos) gdiWeight = 900;
        else if (s.find("light") != std::string::npos) gdiWeight = 300;
        else if (s.find("medium") != std::string::npos) gdiWeight = 500;
        else if (s.find("bold") != std::string::npos) gdiWeight = FW_BOLD;
    }

    static std::string TrimString(const std::string& s) {
        size_t a = 0, b = s.size();
        while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
        while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
        return s.substr(a, b - a);
    }

    static bool ParseQuotedField(const std::string& line, const char* key, std::string& out) {
        const std::string prefix = std::string(key) + ": \"";
        if (line.rfind(prefix, 0) != 0) return false;
        const size_t start = prefix.size();
        const size_t end = line.find('"', start);
        if (end == std::string::npos) return false;
        out = line.substr(start, end - start);
        return true;
    }

    static int ParseIntField(const std::string& line, const char* key, int fallback) {
        const std::string prefix = std::string(key) + ": ";
        if (line.rfind(prefix, 0) != 0) return fallback;
        int value = 0;
        bool any = false;
        for (size_t i = prefix.size(); i < line.size(); ++i) {
            const char c = line[i];
            if (c < '0' || c > '9') break;
            value = value * 10 + (c - '0');
            any = true;
        }
        return any ? value : fallback;
    }

    // Minimal line parser for METADATA.pb: extracts the `fonts { ... }` blocks.
    static bool ParseMetadataFaces(const std::string& text, std::vector<GoogleMetaFace>& out) {
        bool inFonts = false;
        GoogleMetaFace cur;
        bool haveCur = false;
        size_t pos = 0;
        while (pos <= text.size()) {
            const size_t nl = text.find('\n', pos);
            const std::string line = TrimString(text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos));
            if (!inFonts) {
                if (line.rfind("fonts {", 0) == 0) {
                    inFonts = true;
                    cur = GoogleMetaFace{};
                    haveCur = false;
                }
            } else if (line == "}") {
                if (haveCur && IsValidFileName(cur.filename)) out.push_back(cur);
                inFonts = false;
            } else {
                std::string val;
                if (ParseQuotedField(line, "filename", val)) { cur.filename = val; haveCur = true; }
                else if (ParseQuotedField(line, "style", val)) { cur.italic = (val == "italic"); }
                else if (line.rfind("weight: ", 0) == 0) { cur.weight = ParseIntField(line, "weight", 400); }
            }
            if (nl == std::string::npos) break;
            pos = nl + 1;
        }
        return !out.empty();
    }

    // Picks the metadata face closest to each requested weight in the same style
    // (falling back to the other style only if the family has no matching style).
    static bool SelectGoogleFaces(const std::vector<GoogleMetaFace>& meta, const std::vector<GoogleFontRequest>& requests, std::vector<GoogleMetaFace>& selected) {
        for (const auto& req : requests) {
            int bestSame = -1, bestAny = -1;
            int distSame = 1000000, distAny = 1000000;
            for (int i = 0; i < static_cast<int>(meta.size()); ++i) {
                const int dist = std::abs(meta[i].weight - req.weight);
                if (meta[i].italic == req.italic) {
                    if (bestSame < 0 || dist < distSame) { bestSame = i; distSame = dist; }
                } else if (bestAny < 0 || dist < distAny) {
                    bestAny = i;
                    distAny = dist;
                }
            }
            const int chosen = bestSame >= 0 ? bestSame : bestAny;
            if (chosen < 0) return false;
            selected.push_back(meta[chosen]);
        }
        return !selected.empty();
    }

    // Resolve metadata, download missing files, and parse TTF names into job.faces.
    // When allowNetwork is false this only uses the on-disk cache.
    static bool PrepareGoogleJob(GoogleJob& job, bool allowNetwork) {
        const std::string baseUrl = "https://raw.githubusercontent.com/google/fonts/" + job.commit +
            "/ofl/" + UrlEncode(job.slug) + "/";
        const std::string commitShort = job.commit.substr(0, (std::min)(static_cast<size_t>(8), job.commit.size()));
        const std::string metaPath = job.cacheDir + "\\METADATA-" + commitShort + ".pb";
        std::vector<unsigned char> metaBytes;
        // "main" is a moving branch: refresh metadata, but fall back to the cached
        // copy if the network is unavailable.
        bool metaLoaded = (job.commit != "main") && ReadFileBytes(metaPath, metaBytes);
        if (!metaLoaded) {
            if (allowNetwork && !job.cancel.load() &&
                DownloadUrlToFile(baseUrl + "METADATA.pb", metaPath, &job.cancel)) {
                metaLoaded = ReadFileBytes(metaPath, metaBytes);
            }
            if (!metaLoaded) metaLoaded = ReadFileBytes(metaPath, metaBytes);
        }
        if (!metaLoaded) return false;
        const std::string metaText(metaBytes.begin(), metaBytes.end());
        std::vector<GoogleMetaFace> meta;
        if (!ParseMetadataFaces(metaText, meta)) return false;
        std::vector<GoogleMetaFace> selected;
        if (!SelectGoogleFaces(meta, job.requests, selected)) return false;

        std::unordered_map<std::string, bool> seen;
        for (const auto& mf : selected) {
            if (seen.count(mf.filename)) continue;
            seen[mf.filename] = true;
            const std::string path = job.cacheDir + "\\" + mf.filename;
            if (!IsCachedFile(path)) {
                if (!allowNetwork || job.cancel.load()) return false;
                if (!DownloadUrlToFile(baseUrl + UrlEncode(mf.filename), path, &job.cancel)) return false;
            }
        }

        std::unordered_map<std::string, std::pair<std::string, std::string>> names;
        for (const auto& mf : selected) {
            if (names.count(mf.filename)) continue;
            std::string fam, sub;
            if (!ReadTtfFamilyNames(job.cacheDir + "\\" + mf.filename, fam, sub) || fam.empty()) return false;
            names[mf.filename] = { fam, sub };
        }

        job.faces.clear();
        job.files.clear();
        std::unordered_map<std::string, bool> fileSeen;
        for (size_t i = 0; i < job.requests.size(); ++i) {
            const auto& req = job.requests[i];
            const auto& mf = selected[i];
            const auto& nm = names[mf.filename];
            GoogleFaceDef fd;
            fd.weight = req.weight;
            fd.italic = req.italic;
            fd.faceName = job.faceOverride.empty() ? nm.first : job.faceOverride;
            GdiStyleFromSubfamily(nm.second, fd.gdiWeight, fd.gdiItalic);
            fd.variable = mf.filename.find('[') != std::string::npos;
            job.faces.push_back(fd);
            if (!fileSeen.count(mf.filename)) {
                fileSeen[mf.filename] = true;
                job.files.push_back(job.cacheDir + "\\" + mf.filename);
            }
        }

        int baseIdx = 0;
        int bestDist = 1000000;
        bool foundUpright = false;
        for (size_t i = 0; i < job.requests.size(); ++i) {
            if (job.requests[i].italic) continue;
            const int dist = std::abs(job.requests[i].weight - 400);
            if (!foundUpright || dist < bestDist) {
                foundUpright = true;
                bestDist = dist;
                baseIdx = static_cast<int>(i);
            }
        }
        job.baseWeight = job.requests[baseIdx].weight;
        job.baseItalic = job.requests[baseIdx].italic;
        return true;
    }

    static DWORD WINAPI GoogleDownloadThread(LPVOID param) {
        GoogleJob* job = static_cast<GoogleJob*>(param);
        EnsureDirectory(job->cacheDir);
        const bool ok = PrepareGoogleJob(*job, true);
        job->state.store((ok && !job->cancel.load()) ? 2 : 3);
        return 0;
    }

    static void UnregisterGoogleFiles(const std::vector<std::string>& files) {
        for (const auto& path : files) {
            auto it = std::find(m_googleRegisteredFiles.begin(), m_googleRegisteredFiles.end(), path);
            if (it != m_googleRegisteredFiles.end()) {
                RemoveFontResourceExA(path.c_str(), FR_PRIVATE, NULL);
                m_googleRegisteredFiles.erase(it);
            }
        }
    }

    static void EraseFontsWithPrefix(const std::string& prefix) {
        for (auto it = m_fonts.begin(); it != m_fonts.end();) {
            if (it->first.rfind(prefix, 0) == 0) {
                if (it->second.pD3dFont) it->second.pD3dFont->Release();
                it = m_fonts.erase(it);
            } else {
                ++it;
            }
        }
    }

    static void ReplaceFontDef(const std::string& id, FontDef def) {
        auto it = m_fonts.find(id);
        if (it != m_fonts.end() && it->second.pD3dFont) {
            it->second.pD3dFont->Release();
        }
        m_fonts[id] = std::move(def);
    }

    // Game-thread apply: register files, store face map, and create the base font.
    static bool ApplyGoogleJob(GoogleJob& job) {
        std::vector<std::string> addedNow;
        for (const auto& path : job.files) {
            if (std::find(m_googleRegisteredFiles.begin(), m_googleRegisteredFiles.end(), path) != m_googleRegisteredFiles.end()) {
                continue;
            }
            if (AddFontResourceExA(path.c_str(), FR_PRIVATE, NULL) <= 0) {
                UnregisterGoogleFiles(addedNow);
                return false;
            }
            m_googleRegisteredFiles.push_back(path);
            addedNow.push_back(path);
        }

        const GoogleFaceDef* baseFace = nullptr;
        for (const auto& f : job.faces) {
            if (f.weight == job.baseWeight && f.italic == job.baseItalic) { baseFace = &f; break; }
        }
        if (!baseFace && !job.faces.empty()) baseFace = &job.faces[0];
        if (!baseFace) {
            UnregisterGoogleFiles(addedNow);
            return false;
        }

        int oversample = 1;
        ID3DXFont* pFont = CreateFontResource(job.height, baseFace->gdiWeight, baseFace->gdiItalic, baseFace->faceName, &oversample);
        if (!pFont) {
            UnregisterGoogleFiles(addedNow);
            return false;
        }

        m_googleFaces[job.fontId] = job.faces;
        EraseFontsWithPrefix(job.fontId + "#");
        FontDef def;
        def.id = job.fontId;
        def.faceName = baseFace->faceName;
        def.height = job.height;
        def.weight = baseFace->weight;
        def.italic = baseFace->italic;
        def.isGoogleFamily = true;
        def.googleKey = job.fontId;
        def.oversample = oversample;
        def.pD3dFont = pFont;
        def.isCustomFile = false;
        ReplaceFontDef(job.fontId, def);
        if (m_defaultFontId.empty() || job.fontId == "default") m_defaultFontId = "default";
        job.applied = true;
        return true;
    }

    static void WaitForGoogleJobs() {
        for (auto& job : m_googleJobs) {
            if (job) job->cancel.store(true);
        }
        for (auto& job : m_googleJobs) {
            if (!job) continue;
            if (job->thread) {
                WaitForSingleObject(job->thread, INFINITE);
                CloseHandle(job->thread);
                job->thread = nullptr;
            }
        }
        m_googleJobs.clear();
    }

    static void ReleaseGoogleRegistered() {
        for (const auto& path : m_googleRegisteredFiles) {
            RemoveFontResourceExA(path.c_str(), FR_PRIVATE, NULL);
        }
        m_googleRegisteredFiles.clear();
        m_googleFaces.clear();
    }
public:
    static constexpr unsigned int kHookD3DLost = 0x5A010011u;
    static constexpr unsigned int kHookD3DReset = 0x5A010012u;
    static constexpr unsigned int kHookShutdownRw = 0x5A010013u;

    static void OnD3DLost() {
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) def.pD3dFont->OnLostDevice();
        }
        if (m_textSprite) m_textSprite->OnLostDevice();
    }

    static void OnD3DReset() {
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) def.pD3dFont->OnResetDevice();
        }
        if (m_textSprite) m_textSprite->OnResetDevice();
    }

    static void Init() {
        if (m_initialized) return;
        m_initialized = true;

        // Explicit hook IDs so Shutdown() can unsubscribe before ASI unload.
        plugin::Events::d3dLostEvent.AddAfterAtId(kHookD3DLost, [] { OnD3DLost(); });
        plugin::Events::d3dResetEvent.AddAfterAtId(kHookD3DReset, [] { OnD3DReset(); });
        // Do not unsubscribe inside this callback (it would mutate the list being iterated);
        // ReleaseFonts only frees resources. sa_ui::Shutdown() removes hooks explicitly.
        plugin::Events::shutdownRwEvent.AddAfterAtId(kHookShutdownRw, [] { ReleaseFonts(); });
    }

    // Load TrueType / OpenType font from .ttf or .otf file on disk.
    // Auto-resolves:
    // 1. Relative to .asi folder (e.g. modloader/MyMod/fonts/Font.ttf)
    // 2. Relative to GTA SA game folder
    // 3. Absolute path
    static bool LoadFromFile(const std::string& fontId, const std::string& filePath, const std::string& faceName, int height = 16, int weight = FW_NORMAL, const std::string& fallbackFace = "", bool italic = false) {
        Init();

        std::string resolvedPath = filePath;
        int registered = AddFontResourceExA(resolvedPath.c_str(), FR_PRIVATE, NULL);

        // Try relative to .asi directory (PLUGIN_PATH)
        if (registered <= 0) {
            char pluginRelative[MAX_PATH];
            plugin::paths::GetPluginDirRelativePathA(pluginRelative, filePath.c_str());
            registered = AddFontResourceExA(pluginRelative, FR_PRIVATE, NULL);
            if (registered > 0) {
                resolvedPath = pluginRelative;
            }
        }

        // Try relative to game directory (GAME_PATH)
        if (registered <= 0) {
            char gameRelative[MAX_PATH];
            plugin::paths::GetGameDirRelativePathA(gameRelative, filePath.c_str());
            registered = AddFontResourceExA(gameRelative, FR_PRIVATE, NULL);
            if (registered > 0) {
                resolvedPath = gameRelative;
            }
        }

        int oversample = 1;
        ID3DXFont* pFont = CreateFontResource(height, weight, italic, faceName, &oversample);
        std::string finalFace = faceName;
        if (!pFont && !fallbackFace.empty()) {
            pFont = CreateFontResource(height, weight, italic, fallbackFace, &oversample);
            if (pFont) finalFace = fallbackFace;
        }
        if (!pFont) {
            return false;
        }

        FontDef def;
        def.id = fontId;
        def.filePath = resolvedPath;
        def.faceName = finalFace;
        def.height = height;
        def.weight = weight;
        def.italic = italic;
        def.oversample = oversample;
        def.pD3dFont = pFont;
        def.isCustomFile = (registered > 0);

        ReplaceFontDef(fontId, def);
        if (m_defaultFontId.empty() || fontId == "default") {
            m_defaultFontId = fontId;
        }

        return true;
    }

    // Load system font (e.g. "Segoe UI", "Arial", "Consolas")
    static bool LoadSystem(const std::string& fontId, const std::string& faceName, int height = 16, int weight = FW_NORMAL, bool italic = false) {
        Init();
        int oversample = 1;
        ID3DXFont* pFont = CreateFontResource(height, weight, italic, faceName, &oversample);
        if (!pFont) {
            return false;
        }

        FontDef def;
        def.id = fontId;
        def.faceName = faceName;
        def.height = height;
        def.weight = weight;
        def.italic = italic;
        def.oversample = oversample;
        def.pD3dFont = pFont;
        def.isCustomFile = false;

        ReplaceFontDef(fontId, def);
        if (m_defaultFontId.empty() || fontId == "default") {
            m_defaultFontId = fontId;
        }

        return true;
    }

    static inline bool m_useCustomFont = true;

    static void SetUseCustomFont(bool enabled) {
        m_useCustomFont = enabled;
        if (m_useCustomFont && m_fonts.empty()) {
            EnsureCustomFonts();
        }
    }

    static bool IsUseCustomFont() {
        return m_useCustomFont;
    }

    static void EnsureCustomFonts() {
        if (!m_fonts.empty()) return;
        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return;

        static const std::vector<std::string> artCondFiles = {
            "6hud\\fonts\\art_condensed.ttf",
            "6hud/fonts/art_condensed.ttf",
            "6hud\\assets\\fonts\\art_condensed.ttf",
            "6hud/assets/fonts/art_condensed.ttf",
            "assets\\fonts\\art_condensed.ttf",
            "assets/fonts/art_condensed.ttf"
        };
        static const std::vector<std::string> pricedownFiles = {
            "6hud\\fonts\\pricedown.ttf",
            "6hud/fonts/pricedown.ttf",
            "6hud\\assets\\fonts\\pricedown.ttf",
            "6hud/assets/fonts/pricedown.ttf",
            "assets\\fonts\\pricedown.ttf",
            "assets/fonts/pricedown.ttf"
        };
        static const std::vector<std::string> artFiles = {
            "6hud\\fonts\\art.ttf",
            "6hud/fonts/art.ttf",
            "6hud\\assets\\fonts\\art.ttf",
            "6hud/assets/fonts/art.ttf",
            "assets\\fonts\\art.ttf",
            "assets/fonts/art.ttf"
        };

        // 1. Menu font -> art.ttf regular (16px) for relaxed, open kerning
        for (const auto& path : artFiles) {
            if (LoadFromFile("menu", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : artFiles) {
            if (LoadFromFile("default", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }

        // 2. Section font -> art.ttf bold (16px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("section", path, "GTAArtDeco", 16, FW_BOLD, "GTAArtDeco Condensed Heavy")) break;
        }

        // 3. Title font -> art.ttf bold (24px) | Pricedown font -> pricedown.ttf (24px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("title", path, "GTAArtDeco", 24, FW_BOLD, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : pricedownFiles) {
            if (LoadFromFile("pricedown", path, "PricedownGTAVInt", 24, FW_BOLD, "Pricedown")) break;
        }

        // 4. Small / Body / Else font -> art.ttf (small: 14px, body: 16px)
        for (const auto& path : artFiles) {
            if (LoadFromFile("small", path, "GTAArtDeco", 14, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
        for (const auto& path : artFiles) {
            if (LoadFromFile("body", path, "GTAArtDeco", 16, FW_NORMAL, "GTAArtDeco Condensed Heavy")) break;
        }
    }

    static void EnsureDefaultFonts() {
        EnsureCustomFonts();
    }

    static void SetDefault(const std::string& fontId) {
        m_defaultFontId = fontId;
    }

    // Default font stack: Source Sans Pro (Google Fonts ofl/sourcesanspro,
    // cached/downloaded) -> Segoe UI -> Arial -> native CFont fallback.
    // Missing files download in the background; PollPendingFonts() swaps the
    // family in on the game thread once ready.
    static bool LoadDefaultFont(int height = 16, int weight = FW_NORMAL) {
        Init();
        const int h = height > 0 ? height : 16;
        static const int weights[] = { 400, 600, 700, 300, 200, 900 };
        std::vector<GoogleFontRequest> faces;
        for (int w : weights) {
            faces.push_back({ w, false });
            faces.push_back({ w, true });
        }
        if (LoadGoogleFamily("sourcesanspro", "default", faces, h, "", kSspCommit)) return true;
        if (LoadSystem("default", "Segoe UI", h, weight)) return true;
        if (LoadSystem("default", "Arial", h, weight)) return true;
        return false;
    }

    // Load a family from github.com/google/fonts ofl/<slug> (the folder name).
    // Only the requested weights/styles are downloaded and cached under
    // %LOCALAPPDATA%\sa_ui\fonts\google\<slug>. Returns true when ready now;
    // false when a background download started (UI falls back to the default
    // font until PollPendingFonts() applies the family).
    static bool LoadGoogleFamily(const std::string& slug, const std::string& fontId,
        const std::vector<GoogleFontRequest>& requests, int height = 16,
        const std::string& faceOverride = "", const std::string& commit = "") {
        Init();
        if (!IsValidSlug(slug) || fontId.empty() || requests.empty()) return false;
        const std::string useCommit = commit.empty() ? std::string(kGoogleFontsCommit) : commit;
        if (!IsValidCommit(useCommit)) return false;
        auto existing = m_fonts.find(fontId);
        if (m_googleFaces.find(fontId) != m_googleFaces.end() && existing != m_fonts.end() && existing->second.isGoogleFamily) {
            return true;
        }
        for (const auto& j : m_googleJobs) {
            if (j && j->fontId == fontId && j->state.load() != 3) return false;
        }

        auto job = std::make_shared<GoogleJob>();
        job->slug = slug;
        job->fontId = fontId;
        job->commit = useCommit;
        job->faceOverride = faceOverride;
        job->requests = requests;
        job->height = height > 0 ? height : 16;
        job->cacheDir = GoogleCacheRoot() + "\\" + slug;
        if (PrepareGoogleJob(*job, false) && ApplyGoogleJob(*job)) return true;

        job->state.store(1);
        DWORD tid = 0;
        job->thread = CreateThread(nullptr, 0, GoogleDownloadThread, job.get(), 0, &tid);
        if (!job->thread) {
            job->state.store(3);
            return false;
        }
        m_googleJobs.push_back(job);
        return false;
    }

    // Called each frame on the game thread: applies finished background font
    // downloads (register faces + create base font + swap out fallback).
    static void PollPendingFonts() {
        for (auto it = m_googleJobs.begin(); it != m_googleJobs.end();) {
            auto job = *it;
            if (!job) { it = m_googleJobs.erase(it); continue; }
            const int st = job->state.load();
            if (st == 1) { ++it; continue; }
            if (job->thread) {
                WaitForSingleObject(job->thread, 500);
                CloseHandle(job->thread);
                job->thread = nullptr;
            }
            if (st == 2 && !job->applied) {
                ApplyGoogleJob(*job);
            }
            it = m_googleJobs.erase(it);
        }
    }

    // Return a font resource at a specific pixel height, weight and slant,
    // creating it on demand from the base font's face. Falls back to the base font.
    static FontDef* GetSized(const std::string& fontId, int height, int weight = 0, bool italic = false) {
        if (!m_useCustomFont) return nullptr;
        if (height <= 0) return Get(fontId);
        if (m_fonts.empty()) EnsureCustomFonts();
        const std::string& baseId = fontId.empty() ? m_defaultFontId : fontId;
        FontDef* base = Get(baseId);
        if (!base) return nullptr;

        const int reqWeight = weight > 0 ? weight : base->weight;
        const bool reqItalic = italic || base->italic;
        if (base->height == height && base->weight == reqWeight && base->italic == reqItalic) {
            return base;
        }

        std::string faceName = base->faceName;
        int gdiWeight = reqWeight;
        bool gdiItalic = reqItalic;
        if (base->isGoogleFamily) {
            auto facesIt = m_googleFaces.find(base->googleKey);
            if (facesIt != m_googleFaces.end() && !facesIt->second.empty()) {
                const GoogleFaceDef* best = nullptr;
                int bestDist = 1000000;
                bool bestSame = false;
                for (const auto& f : facesIt->second) {
                    const bool sameStyle = (f.italic == reqItalic);
                    const int dist = std::abs(f.weight - reqWeight);
                    if (!best || (sameStyle && !bestSame) || (sameStyle == bestSame && dist < bestDist)) {
                        best = &f;
                        bestDist = dist;
                        bestSame = sameStyle;
                    }
                }
                if (best) {
                    faceName = best->faceName;
                    gdiWeight = best->gdiWeight;
                    gdiItalic = best->gdiItalic;
                }
            }
        }

        const std::string sizedId = baseId + "#" + std::to_string(height) + "#" +
            std::to_string(reqWeight) + (reqItalic ? "i" : "n");
        auto it = m_fonts.find(sizedId);
        if (it != m_fonts.end()) return &it->second;

        IDirect3DDevice9* dev = GetDevice();
        if (!dev) return base;

        int oversample = 1;
        ID3DXFont* pFont = CreateFontResource(height, gdiWeight, gdiItalic, faceName, &oversample);
        if (!pFont) return base;

        FontDef def = *base;
        def.id = sizedId;
        def.faceName = faceName;
        def.height = height;
        def.weight = reqWeight;
        def.italic = reqItalic;
        def.oversample = oversample;
        def.pD3dFont = pFont;
        def.isCustomFile = false; // the face resource is owned by the base entry
        m_fonts[sizedId] = def;
        return &m_fonts[sizedId];
    }

    static void DrawSized(const std::string& fontId, int height, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT | DT_NOCLIP, int weight = 0, bool italic = false) {
        if (!text || !text[0]) return;
        if (m_useCustomFont) {
            FontDef* f = GetSized(fontId, height, weight, italic);
            if (f && f->pD3dFont) {
                IDirect3DDevice9* dev = GetDevice();
                if (dev) {
                    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                }
                DWORD d3dFlags = alignFlags;
                if ((d3dFlags & DT_VCENTER) && !(d3dFlags & DT_WORDBREAK)) d3dFlags |= DT_SINGLELINE;
                DrawFontA(f, text, rect, d3dFlags, D3DCOLOR_RGBA(color.r, color.g, color.b, color.a));
                return;
            }
        }
        Draw(fontId, text, rect, color, alignFlags);
    }

    static void MeasureSized(const std::string& fontId, int height, const char* text, float* outW, float* outH, float maxWidth = 0.0f, bool wrap = false, int weight = 0, bool italic = false) {
        if (!text || !text[0]) {
            if (outW) *outW = 0.0f;
            if (outH) *outH = 0.0f;
            return;
        }
        if (m_useCustomFont) {
            FontDef* f = GetSized(fontId, height, weight, italic);
            if (f && f->pD3dFont) {
                const int ov = f->oversample > 1 ? f->oversample : 1;
                RECT rc = { 0, 0, maxWidth > 0.0f ? static_cast<LONG>(std::lround(maxWidth * ov)) : 0L, 0 };
                DWORD flags = DT_CALCRECT;
                if (wrap && maxWidth > 0.0f) flags |= DT_WORDBREAK;
                f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, flags, 0);
                if (outW) *outW = static_cast<float>(rc.right - rc.left) / static_cast<float>(ov);
                if (outH) *outH = static_cast<float>(rc.bottom - rc.top) / static_cast<float>(ov);
                return;
            }
        }
        Measure(fontId, text, outW, outH, maxWidth, wrap);
    }

    static FontDef* Get(const std::string& fontId = "") {
        if (!m_useCustomFont) return nullptr;
        if (m_fonts.empty()) {
            EnsureCustomFonts();
        }
        const std::string& target = fontId.empty() ? m_defaultFontId : fontId;
        auto it = m_fonts.find(target);
        if (it != m_fonts.end()) return &it->second;

        if ((target == "menu" || target == "default" || target.empty()) && m_fonts.find("default") != m_fonts.end()) {
            return &m_fonts["default"];
        }
        if ((target == "title" || target == "pricedown") && m_fonts.find("pricedown") != m_fonts.end()) {
            return &m_fonts["pricedown"];
        }
        if (m_fonts.find("small") != m_fonts.end()) {
            return &m_fonts["small"];
        }
        if (m_fonts.find("default") != m_fonts.end()) {
            return &m_fonts["default"];
        }
        return nullptr;
    }

    static void Draw(const std::string& fontId, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT | DT_NOCLIP) {
        if (!text || !text[0]) return;

        if (m_useCustomFont) {
            FontDef* f = Get(fontId);
            if (f && f->pD3dFont) {
                IDirect3DDevice9* dev = GetDevice();
                if (dev) {
                    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
                    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                }
                D3DCOLOR d3dCol = D3DCOLOR_RGBA(color.r, color.g, color.b, color.a);
                DWORD d3dFlags = alignFlags;
                if ((d3dFlags & DT_VCENTER) && !(d3dFlags & DT_WORDBREAK)) {
                    d3dFlags |= DT_SINGLELINE;
                }
                DrawFontA(f, text, rect, d3dFlags, d3dCol);
                return;
            }
        }

        // Native GTA SA CFont fallback (when custom fonts disabled or unavailable)
        CFont::SetColor(color);
        CFont::SetBackground(false, false);
        CFont::SetProportional(true);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        if (fontId == "title" || fontId == "pricedown") {
            CFont::SetFontStyle(FONT_PRICEDOWN);
            CFont::SetScale(0.58f, 1.38f);
        } else {
            CFont::SetFontStyle(FONT_MENU);
            if (fontId == "small") {
                CFont::SetScale(0.30f, 0.82f);
            } else {
                CFont::SetScale(0.36f, 0.96f);
            }
        }
        CFont::SetWrapx(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetCentreSize(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetRightJustifyWrap(0.0f);
        float textY = (alignFlags & DT_VCENTER) ? (rect.top + std::max(0.0f, (rect.bottom - rect.top - 12.0f) * 0.5f)) : rect.top;
        if (alignFlags & DT_CENTER) {
            CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
            CFont::PrintString(rect.left + (rect.right - rect.left) * 0.5f, textY, const_cast<char*>(text));
        } else if (alignFlags & DT_RIGHT) {
            CFont::SetOrientation(eFontAlignment::ALIGN_RIGHT);
            CFont::PrintString(rect.right, textY, const_cast<char*>(text));
        } else {
            CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
            CFont::PrintString(rect.left, textY, const_cast<char*>(text));
        }
    }

    static void DrawGameFont(GameFontStyle style, const char* text, CRect rect, CRGBA color, float scaleX = 0.35f, float scaleY = 0.95f, DWORD alignFlags = ALIGN_LEFT) {
        if (!text || !text[0]) return;

        CFont::SetScale(scaleX, scaleY);
        CFont::SetColor(color);
        CFont::SetBackground(false, false);
        CFont::SetProportional(true);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        CFont::SetFontStyle(style == GameFontStyle::Gothic ? FONT_GOTHIC :
                            style == GameFontStyle::Subtitle ? FONT_SUBTITLES :
                            style == GameFontStyle::Menu ? FONT_MENU : FONT_PRICEDOWN);
        CFont::SetWrapx(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetCentreSize(static_cast<float>(RsGlobal.maximumWidth));
        CFont::SetRightJustifyWrap(0.0f);

        float textY = (alignFlags & DT_VCENTER) ? (rect.top + std::max(0.0f, (rect.bottom - rect.top - (14.0f * (scaleY / 0.95f))) * 0.5f)) : rect.top;
        if (alignFlags & DT_CENTER) {
            CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
            CFont::PrintString(rect.left + (rect.right - rect.left) * 0.5f, textY, const_cast<char*>(text));
        } else if (alignFlags & DT_RIGHT) {
            CFont::SetOrientation(eFontAlignment::ALIGN_RIGHT);
            CFont::PrintString(rect.right, textY, const_cast<char*>(text));
        } else {
            CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
            CFont::PrintString(rect.left, textY, const_cast<char*>(text));
        }
    }

    static void Measure(const std::string& fontId, const char* text, float* outW, float* outH, float maxWidth = 0.0f, bool wrap = false) {
        if (!text || !text[0]) {
            if (outW) *outW = 0.0f;
            if (outH) *outH = 0.0f;
            return;
        }

        FontDef* f = Get(fontId);
        if (f && f->pD3dFont) {
            const int ov = f->oversample > 1 ? f->oversample : 1;
            RECT rc = { 0, 0, maxWidth > 0.0f ? static_cast<LONG>(std::lround(maxWidth * ov)) : 0L, 0 };
            DWORD flags = DT_CALCRECT;
            if (wrap && maxWidth > 0.0f) flags |= DT_WORDBREAK;
            f->pD3dFont->DrawTextA(nullptr, text, -1, &rc, flags, 0);
            if (outW) *outW = static_cast<float>(rc.right - rc.left) / static_cast<float>(ov);
            if (outH) *outH = static_cast<float>(rc.bottom - rc.top) / static_cast<float>(ov);
            return;
        }

        // Approximate native CFont metrics (native text is drawn at ~0.36 scale, ~14px line).
        const float lineHeight = 15.0f;
        if (wrap && maxWidth > 0.0f) {
            float lineWidth = 0.0f;
            float bestWidth = 0.0f;
            int lines = 1;
            for (const char* p = text; *p; ++p) {
                if (*p == '\n') {
                    bestWidth = (std::max)(bestWidth, lineWidth);
                    lineWidth = 0.0f;
                    ++lines;
                    continue;
                }
                const float cw = 7.0f;
                if (lineWidth + cw > maxWidth && lineWidth > 0.0f) {
                    bestWidth = (std::max)(bestWidth, lineWidth);
                    lineWidth = 0.0f;
                    ++lines;
                }
                lineWidth += cw;
            }
            bestWidth = (std::max)(bestWidth, lineWidth);
            if (outW) *outW = (std::min)(bestWidth, maxWidth);
            if (outH) *outH = static_cast<float>(lines) * lineHeight;
            return;
        }

        if (outW) *outW = static_cast<float>(strlen(text) * 7.0f);
        if (outH) *outH = lineHeight;
    }

    static float LineHeight(const std::string& fontId) {
        float w = 0.0f, h = 0.0f;
        Measure(fontId, "Ag", &w, &h);
        return h > 0.0f ? h : 15.0f;
    }

    // Draw a single Unicode glyph (e.g. a Lucide/Tabler icon-font codepoint in
    // the Private Use Area). Uses the wide ID3DXFont path; ANSI DrawTextA would
    // mangle PUA codepoints. No CFont fallback for PUA glyphs (draws nothing).
    static bool DrawGlyphW(const std::string& fontId, int height, wchar_t glyph, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_CENTER | ALIGN_VCENTER) {
        if (glyph == 0 || !m_useCustomFont) return false;
        FontDef* f = GetSized(fontId, height);
        if (!f || !f->pD3dFont) return false;
        IDirect3DDevice9* dev = GetDevice();
        if (dev) {
            dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        }
        const int ov = f->oversample > 1 ? f->oversample : 1;
        RECT baseRc = {
            static_cast<LONG>(std::lround(rect.left)),
            static_cast<LONG>(std::lround(rect.top)),
            static_cast<LONG>(std::lround(rect.right)),
            static_cast<LONG>(std::lround(rect.bottom))
        };
        DWORD flags = alignFlags;
        if (flags & DT_VCENTER) flags |= DT_SINGLELINE;
        const wchar_t str[2] = { glyph, 0 };
        const D3DCOLOR col = D3DCOLOR_RGBA(color.r, color.g, color.b, color.a);
        if (ov > 1) {
            if (BeginTextSprite(ov)) {
                RECT rc = { baseRc.left * ov, baseRc.top * ov, baseRc.right * ov, baseRc.bottom * ov };
                f->pD3dFont->DrawTextW(m_textSprite, str, 1, &rc, flags, col);
                EndTextSprite();
            }
        } else {
            f->pD3dFont->DrawTextW(nullptr, str, 1, &baseRc, flags, col);
        }
        return true;
    }

    static bool MeasureGlyphW(const std::string& fontId, int height, wchar_t glyph, float* outW, float* outH) {
        if (glyph == 0 || !m_useCustomFont) {
            if (outW) *outW = static_cast<float>(height);
            if (outH) *outH = static_cast<float>(height);
            return false;
        }
        FontDef* f = GetSized(fontId, height);
        if (!f || !f->pD3dFont) {
            if (outW) *outW = static_cast<float>(height);
            if (outH) *outH = static_cast<float>(height);
            return false;
        }
        const int ov = f->oversample > 1 ? f->oversample : 1;
        RECT rc = { 0, 0, 0, 0 };
        const wchar_t str[2] = { glyph, 0 };
        f->pD3dFont->DrawTextW(nullptr, str, 1, &rc, DT_CALCRECT | DT_SINGLELINE, 0);
        if (outW) *outW = static_cast<float>(rc.right - rc.left) / static_cast<float>(ov);
        if (outH) *outH = static_cast<float>(rc.bottom - rc.top) / static_cast<float>(ov);
        return true;
    }

    // -----------------------------------------------------------------
    // Native GTA CFont text (Pricedown / Menu / Subtitle / Gothic).
    // Text is queued by CFont::PrintString and drawn when the caller flushes
    // (RenderNativePending) or the game flushes its own buffer.
    // -----------------------------------------------------------------
    static inline bool m_nativePending = false;

    static short NativeStyleId(GameFontStyle style) {
        switch (style) {
        case GameFontStyle::Gothic: return FONT_GOTHIC;
        case GameFontStyle::Subtitle: return FONT_SUBTITLES;
        case GameFontStyle::Menu: return FONT_MENU;
        case GameFontStyle::Pricedown: return FONT_PRICEDOWN;
        }
        return FONT_MENU;
    }

    static void ApplyNativeStyle(GameFontStyle style) {
        CFont::SetFontStyle(NativeStyleId(style));
        CFont::SetProportional(true);
        CFont::SetBackground(false, false);
        CFont::SetDropShadowPosition(0);
        CFont::SetEdge(0);
        // SetColor multiplies alpha by the global AlphaFade; keep it neutral so
        // element opacity is the only alpha multiplier.
        CFont::SetAlphaFade(255.0f);
        CFont::SetDropColor(CRGBA{0, 0, 0, 255});
    }

    // CFont draws glyphs into a cell Scale.y * 20 tall and advances lines by
    // Scale.y * 18. Calibrate Y so text_size(px) gives a px-tall glyph cell,
    // then derive X from the game's vanilla per-style SetScale X:Y ratios,
    // aspect-corrected to the resolution (same factor as StretchX/StretchY vs
    // the 640x448 canvas). Non-uniform X keeps Pricedown/Gothic cells from
    // overlapping.
    static void NativeScaleForPx(GameFontStyle style, int px, float& outSx, float& outSy) {
        const int targetPx = px > 0 ? px : 15;
        float baseRatio = 0.42f / 0.95f; // Menu
        switch (style) {
        case GameFontStyle::Pricedown: baseRatio = 0.60f / 0.80f; break;
        case GameFontStyle::Gothic: baseRatio = 0.90f / 1.70f; break;
        case GameFontStyle::Subtitle: baseRatio = 0.40f / 0.80f; break;
        default: baseRatio = 0.42f / 0.95f; break;
        }
        const float sw = static_cast<float>(RsGlobal.maximumWidth > 0 ? RsGlobal.maximumWidth : 1600);
        const float sh = static_cast<float>(RsGlobal.maximumHeight > 0 ? RsGlobal.maximumHeight : 900);
        const float aspectFactor = (sw / 640.0f) / (sh / 448.0f);

        outSy = static_cast<float>(targetPx) / 20.0f;
        outSx = outSy * baseRatio * aspectFactor;
    }

    // Visual height of `lines` CFont lines: first line cell is 20*sy tall, each
    // following line advances 18*sy.
    static float NativeTextHeight(float sy, short lines) {
        const float n = static_cast<float>(lines < 1 ? 1 : lines);
        return sy * (18.0f * n + 2.0f);
    }

    static void MeasureNative(GameFontStyle style, const char* text, int px, float maxWidth, bool wrap, float* outW, float* outH) {
        if (outW) *outW = 0.0f;
        if (outH) *outH = 0.0f;
        if (!text || !text[0]) return;
        float sx = 0.0f, sy = 0.0f;
        NativeScaleForPx(style, px, sx, sy);
        ApplyNativeStyle(style);
        CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
        CFont::SetScale(sx, sy);
        const float wrapW = (wrap && maxWidth > 0.0f) ? maxWidth : 4096.0f;
        CFont::SetWrapx(wrapW);
        CFont::SetCentreSize(wrapW);
        CFont::SetRightJustifyWrap(0.0f);

        // GetTextRect reports the wrap box width, not the string width; measure
        // the full string and the wrapped line count separately.
        float w = CFont::GetStringWidth(text, true, false);
        if (w < 0.0f) w = -w;
        if (wrap && maxWidth > 0.0f && w > maxWidth) w = maxWidth;
        const short lines = CFont::GetNumberLines(0.0f, 0.0f, text);
        float h = NativeTextHeight(sy, lines);

        if (w <= 0.0f) w = static_cast<float>(strlen(text)) * static_cast<float>(px > 0 ? px : 15) * 0.5f;
        if (h <= 0.0f) h = static_cast<float>(px > 0 ? px : 15);
        if (outW) *outW = w;
        if (outH) *outH = h;
    }

    static void DrawNative(GameFontStyle style, int px, const char* text, CRect rect, CRGBA color, DWORD alignFlags = ALIGN_LEFT) {
        if (!text || !text[0]) return;
        float sx = 0.0f, sy = 0.0f;
        NativeScaleForPx(style, px, sx, sy);
        ApplyNativeStyle(style);
        CFont::SetScale(sx, sy);
        CFont::SetColor(color);

        const bool center = (alignFlags & DT_CENTER) != 0;
        const bool right = (alignFlags & DT_RIGHT) != 0;
        const bool vcenter = (alignFlags & DT_VCENTER) != 0;
        const bool wrap = (alignFlags & DT_WORDBREAK) != 0;
        const float wrapW = (wrap && rect.right > rect.left) ? (rect.right - rect.left) : 4096.0f;

        // Measure while left-aligned so line count uses the same wrap width.
        CFont::SetOrientation(eFontAlignment::ALIGN_LEFT);
        CFont::SetWrapx(wrapW);
        CFont::SetCentreSize(wrapW);
        CFont::SetRightJustifyWrap(0.0f);
        const short lines = CFont::GetNumberLines(0.0f, 0.0f, text);
        float th = NativeTextHeight(sy, lines);
        if (th <= 0.0f) th = static_cast<float>(px > 0 ? px : 15);

        float y = rect.top;
        if (vcenter) {
            y = rect.top + (rect.bottom - rect.top - th) * 0.5f;
            if (y < rect.top) y = rect.top;
        }

        CFont::SetOrientation(center ? eFontAlignment::ALIGN_CENTER : (right ? eFontAlignment::ALIGN_RIGHT : eFontAlignment::ALIGN_LEFT));
        const float x = center ? ((rect.left + rect.right) * 0.5f) : (right ? rect.right : rect.left);
        CFont::PrintString(x, y, text);
        m_nativePending = true;
    }

    // Draw queued native CFont text immediately so it lands in UI paint order.
    static void RenderNativePending() {
        if (!m_nativePending) return;
        m_nativePending = false;
        CFont::RenderFontBuffer();
    }

    // Release D3D fonts + face resources only (safe to call from inside the
    // shutdownRwEvent callback without mutating the hook list being iterated).
    static void ReleaseFonts() {
        // A pending download thread holds a shared_ptr to its job; cancel and
        // wait before tearing down the job list so it can never outlive the module.
        WaitForGoogleJobs();
        for (auto& [id, def] : m_fonts) {
            if (def.pD3dFont) {
                def.pD3dFont->Release();
                def.pD3dFont = nullptr;
            }
            if (def.isCustomFile && !def.filePath.empty()) {
                RemoveFontResourceExA(def.filePath.c_str(), FR_PRIVATE, NULL);
            }
        }
        m_fonts.clear();
        if (m_textSprite) {
            m_textSprite->Release();
            m_textSprite = nullptr;
        }
        m_textSpriteUnavailable = false;
        ReleaseGoogleRegistered();
        m_googleJobs.clear();
        m_initialized = false;
    }

    static void UnsubscribeHooks() {
        plugin::Events::d3dLostEvent.RemoveAfterById(kHookD3DLost);
        plugin::Events::d3dResetEvent.RemoveAfterById(kHookD3DReset);
        plugin::Events::shutdownRwEvent.RemoveAfterById(kHookShutdownRw);
    }

    static void Shutdown() {
        WaitForGoogleJobs();
        UnsubscribeHooks();
        ReleaseFonts();
    }
};

} // namespace platform
} // namespace sa_ui
