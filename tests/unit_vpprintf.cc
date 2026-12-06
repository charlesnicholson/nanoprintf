#include "unit_nanoprintf.h"

#include <climits>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

struct Recorder {
  static void PutC(int c, void *ctx) {
    static_cast<Recorder*>(ctx)->calls.push_back((char)c);
  }

  std::string String() const {
    return calls.empty() ? std::string() : std::string(calls.begin(), calls.end());
  }

  std::vector<char> calls;
};

TEST_CASE("npf_vpprintf") {
  Recorder r;

  SUBCASE("empty string never calls callback") {
    REQUIRE(npf_pprintf(r.PutC, &r, "") == 0);
    REQUIRE(r.calls.empty());
  }

  SUBCASE("single character string") {
    REQUIRE(npf_pprintf(r.PutC, &r, "A") == 1);
    REQUIRE(r.calls.size() == 1);
    REQUIRE(r.calls[0] == 'A');
  }

  SUBCASE("string without format specifiers") {
    std::string const s{"Hello from nanoprintf!"};
    REQUIRE(npf_pprintf(r.PutC, &r, s.c_str()) == (int)s.size());
    REQUIRE(s == r.String());
  }

  SUBCASE("percent literal") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%%") == 1);
    REQUIRE(r.String() == std::string{"%"});
  }

  SUBCASE("character single") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%c", 'A') == 1);
    REQUIRE(r.String() == std::string{"A"});
  }

  SUBCASE("character nul") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%c", 0) == 1);
  }

  SUBCASE("character multiple") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%c%c%c%c", 'A', 'B', 'C', 'D') == 4);
    REQUIRE(r.String() == std::string{"ABCD"});
  }

  SUBCASE("string single") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%s", "abcd") == 4);
    REQUIRE(r.String() == std::string{"abcd"});
  }

  SUBCASE("string empty") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%s", "") == 0);
    REQUIRE(r.String().empty());
  }

  SUBCASE("string multiple") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%s%s%s", "abcd", "e", "fgh") == 8);
    REQUIRE(r.String() == std::string{"abcdefgh"});
  }

  SUBCASE("string precision zero null pointer") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%.0s", nullptr) == 0);
    REQUIRE(r.String() == std::string{""});
  }

  SUBCASE("signed int zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%i", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("signed int positive") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%i", 123) == 3);
    REQUIRE(r.String() == std::string{"123"});
  }

  SUBCASE("signed int negative") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%i", -456) == 4);
    REQUIRE(r.String() == std::string{"-456"});
  }

  SUBCASE("signed int max") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%d", INT_MAX) == 10);
    REQUIRE(r.String() == std::string{"2147483647"});
  }

  SUBCASE("signed int min") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%d", INT_MIN) == 11);
    REQUIRE(r.String() == std::string{"-2147483648"});
  }

  SUBCASE("unsigned int zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%u", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("unsigned int positive") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%u", 45678) == 5);
    REQUIRE(r.String() == std::string{"45678"});
  }

  SUBCASE("unsigned int max u32") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%u", 4294967295u) == 10);
    REQUIRE(r.String() == std::string{"4294967295"});
  }

  SUBCASE("octal zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%o", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("octal positive") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%o", 1234) == 4);
    REQUIRE(r.String() == std::string{"2322"});
  }

  SUBCASE("octal max u32") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%o", 4294967295u) == 11);
    REQUIRE(r.String() == std::string{"37777777777"});
  }

  SUBCASE("hex zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%x", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("hex single digit numeric") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%x", 8) == 1);
    REQUIRE(r.String() == std::string{"8"});
  }

  SUBCASE("hex single digit alpha") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%x", 0xc) == 1);
    REQUIRE(r.String() == std::string{"c"});
  }

  SUBCASE("hex large") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%x", 0x9ABCDEF0) == 8);
    REQUIRE(r.String() == std::string{"9abcdef0"});
  }

  SUBCASE("hex max u32") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%x", 0xFFFFFFFF) == 8);
    REQUIRE(r.String() == std::string{"ffffffff"});
  }

  SUBCASE("hex uppercase") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%X", 0xabcdefab) == 8);
    REQUIRE(r.String() == std::string{"ABCDEFAB"});
  }

  SUBCASE("pointer null") {
#if NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS == 0
    REQUIRE(npf_pprintf(r.PutC, &r, "%p", nullptr) == 1);
    REQUIRE(r.String() == std::string{"0"});
#endif
  }

  SUBCASE("pointer") {
    void *p;
    uintptr_t const u = 1234;
    memcpy(&p, &u, sizeof(p));

#if NANOPRINTF_USE_ALT_FORM_FLAG == 1
    SUBCASE("alt form has 0x") {
      int const n = npf_pprintf(r.PutC, &r, "%#p", p);
      std::string const s = r.String();
      char const *sb = s.c_str();
      REQUIRE(n > 2);
      REQUIRE(*sb == '0');
      ++sb;
      REQUIRE(*sb == 'x');
      ++sb;
      for (int i = 2; i < n - 1; ++i) {
        char const c = *sb++;
        REQUIRE([c]{ return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }());
      }
    }
#endif

    SUBCASE("without alt form, no 0x") {
      int const n = npf_pprintf(r.PutC, &r, "%p", p);
      std::string const s = r.String();
      char const *sb = s.c_str();
      for (int i = 0; i < n - 1; ++i) {
        char const c = *sb++;
        REQUIRE([c]{ return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }());
      }
    }
  }

  SUBCASE("float zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%f", (double)0.f) == 8);
    REQUIRE(r.String() == std::string{"0.000000"});
  }

  SUBCASE("float one") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%f", 1.0) == 8);
    REQUIRE(r.String() == std::string{"1.000000"});
  }

  SUBCASE("field width 1 has no effect") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%1c", 'A') == 1);
    REQUIRE(r.String() == std::string{"A"});
  }

  SUBCASE("field width right justified by default") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%2c", 'A') == 2);
    REQUIRE(r.String() == std::string{" A"});
  }

  SUBCASE("field width left justify flag") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%-2c", 'A') == 2);
    REQUIRE(r.String() == std::string{"A "});
  }

  SUBCASE("prepend sign flag negative") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%+d", -2) == 2);
    REQUIRE(r.String() == std::string{"-2"});
  }

  SUBCASE("prepend sign flag positive for signed conversion") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%+d", 2) == 2);
    REQUIRE(r.String() == std::string{"+2"});
  }

  SUBCASE("prepend sign flag zero") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%+d", 0) == 2);
    REQUIRE(r.String() == std::string{"+0"});
  }

  SUBCASE("prepend sign flag does nothing for unsigned conversion") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%+u", 1) == 1);
    REQUIRE(r.String() == std::string{"1"});
  }

  SUBCASE("prepend space emits space instead of sign when positive") {
    REQUIRE(npf_pprintf(r.PutC, &r, "% d", 1) == 2);
    REQUIRE(r.String() == std::string{" 1"});
  }

  SUBCASE("prepend space emits minus sign when negative") {
    REQUIRE(npf_pprintf(r.PutC, &r, "% d", -1) == 2);
    REQUIRE(r.String() == std::string{"-1"});
  }

  SUBCASE("leading zero-pad flag is honored for char (undefined)") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%010c", 'A') == 10);
    REQUIRE(r.String() == std::string{"000000000A"});
  }

  SUBCASE("leading zero-pad flag is honored for string (undefined)") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%05s", "ABCD") == 5);
    REQUIRE(r.String() == std::string{"0ABCD"});
  }

  SUBCASE("alternative flag: hex doesn't prepend 0x if value is 0") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%#x", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("alternative flag: hex uppercase 0X") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%#X", 1) == 3);
    REQUIRE(r.String() == std::string{"0X1"});
  }

  SUBCASE("alternative flag: hex lowercase 0x") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%#x", 1) == 3);
    REQUIRE(r.String() == std::string{"0x1"});
  }

  SUBCASE("alternative flag: octal doesn't prepend 0 if value is 0") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%#o", 0) == 1);
    REQUIRE(r.String() == std::string{"0"});
  }

  SUBCASE("alterinative flag: octal non-zero value") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%#o", 2) == 2);
    REQUIRE(r.String() == std::string{"02"});
  }
}

#if NANOPRINTF_USE_WIDE_FORMAT_SPECIFIERS == 1
struct WideRecorder {
  static void PutC(int c, void *ctx) {
    static_cast<WideRecorder*>(ctx)->calls.push_back(c);
  }

  std::vector<int> calls;
};

TEST_CASE("npf_vpprintf wide") {
  WideRecorder r;
  using V = std::vector<int>;

  SUBCASE("lc passes the value through") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%lc", L'A') == 1);
    REQUIRE(r.calls == V{'A'});
  }

  SUBCASE("lc above 0xFF") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%lc", L'\x2192') == 1);
    REQUIRE(r.calls == V{0x2192});
  }

  SUBCASE("lc of zero emits a zero, like c") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%lc", L'\0') == 1);
    REQUIRE(r.calls == V{0});
  }

  SUBCASE("ls passes each element through") {
    static wchar_t const s[] = {0xE9, 0x2192, 0xD83D, 0xDE00, 0};
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls", s) == 4);
    REQUIRE(r.calls == V{0xE9, 0x2192, 0xD83D, 0xDE00});
  }

  SUBCASE("ls neither joins nor splits surrogate pairs") {
#if WCHAR_MAX > 0xFFFF
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls", L"\U0001F600") == 1);
    REQUIRE(r.calls == V{0x1F600});
#else
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls", L"\U0001F600") == 2);
    REQUIRE(r.calls == V{0xD83D, 0xDE00});
#endif
  }

  SUBCASE("ls empty") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls", L"") == 0);
    REQUIRE(r.calls.empty());
  }

  SUBCASE("ls null pointer prints nothing") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls", static_cast<wchar_t const *>(nullptr)) == 0);
    REQUIRE(r.calls.empty());
  }

  SUBCASE("ls precision counts elements") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%.2ls", L"\x2190\x2191\x2192") == 2);
    REQUIRE(r.calls == V{0x2190, 0x2191});
  }

  SUBCASE("ls field width counts elements") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%4ls", L"\x2192") == 4);
    REQUIRE(r.calls == V{' ', ' ', ' ', 0x2192});
  }

  SUBCASE("ls left justified") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%-3ls|", L"ab") == 4);
    REQUIRE(r.calls == V{'a', 'b', ' ', '|'});
  }

  SUBCASE("lc field width") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%3lc", L'\x2192') == 3);
    REQUIRE(r.calls == V{' ', ' ', 0x2192});
  }

  SUBCASE("mixes with narrow conversions") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls %s %d", L"ab", "cd", 7) == 7);
    REQUIRE(r.calls == V{'a', 'b', ' ', 'c', 'd', ' ', '7'});
  }

  SUBCASE("npf_snprintf narrows each element to char") {
    char buf[8];
    REQUIRE(npf_snprintf(buf, sizeof(buf), "%ls", L"ab\xE9") == 3);
    REQUIRE(std::string(buf) == std::string("ab\xE9"));
  }

  SUBCASE("npf_snprintf: U+0100 is an embedded NUL, and the rest still counts") {
    char buf[8];
    REQUIRE(npf_snprintf(buf, sizeof(buf), "%ls", L"a\x0100" L"b\x0141") == 4);
    REQUIRE(std::memcmp(buf, "a\0bA", 5) == 0);
  }

  SUBCASE("ls precision reads no further than it prints") {
    static wchar_t const s[2] = {0x2190, 0x2191};  // unterminated
    REQUIRE(npf_pprintf(r.PutC, &r, "%.2ls", s) == 2);
    REQUIRE(r.calls == V{0x2190, 0x2191});
  }

  SUBCASE("ls star width and precision") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%*.*ls|", -3, 1, L"\x2190\x2191") == 4);
    REQUIRE(r.calls == V{0x2190, ' ', ' ', '|'});
  }

  SUBCASE("n after ls counts elements") {
    int n = -1;
    REQUIRE(npf_pprintf(r.PutC, &r, "%ls%n", L"\x2190\x2191", &n) == 2);
    REQUIRE(n == 2);
  }

  SUBCASE("lc does not leak into a following c") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%lc%c%%", L'\x2192', 'x') == 3);
    REQUIRE(r.calls == V{0x2192, 'x', '%'});
  }

  SUBCASE("narrow bytes reach the callback as 0-255, whatever char's signedness") {
    REQUIRE(npf_pprintf(r.PutC, &r, "\xE9%s%c%ls", "\xE9", '\xE9', L"\xE9") == 4);
    REQUIRE(r.calls == V{0xE9, 0xE9, 0xE9, 0xE9});
  }

  SUBCASE("narrow bytes padded and truncated") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%3c|%.1s", '\xFF', "\x80\x81") == 5);
    REQUIRE(r.calls == V{' ', ' ', 0xFF, '|', 0x80});
  }

  SUBCASE("S and C are ls and lc, as XSI, MSVC printf, and -Wformat read them") {
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wformat-non-iso"
#endif
    REQUIRE(npf_pprintf(r.PutC, &r, "%S|%C|%-3S|%.1S", L"\x2192", L'\x2190', L"a", L"xy") == 9);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
    REQUIRE(r.calls == V{0x2192, '|', 0x2190, '|', 'a', ' ', ' ', '|', 'x'});
  }

#if (NANOPRINTF_USE_FIXED_WIDTH_FORMAT_SPECIFIERS == 1) && (NPF_W_BITS_MAX == 64)
  SUBCASE("wN does not make c and s wide, even where it resolves to l") {
    REQUIRE(npf_pprintf(r.PutC, &r, "%w64s%w64c", "ab", 'c') == 3);
    REQUIRE(r.calls == V{'a', 'b', 'c'});
  }
#endif
}

// Elements up to the terminator, without wcslen: the 16-bit wchar_t unit build
// (-fshort-wchar) does not match the host C library's wchar_t.
static std::vector<int> Elems(wchar_t const *s) {
  std::vector<int> v;
  while (*s) { v.push_back(static_cast<int>(*s++)); }
  return v;
}

TEST_CASE("npf_wsnprintf") {
  using V = std::vector<int>;
  wchar_t buf[8];
  for (wchar_t &c : buf) { c = L'$'; }

  SUBCASE("writes wide elements and terminates") {
    REQUIRE(npf_wsnprintf(buf, 8, "%s=%ls %d", "a", L"\x2192", 7) == 5);
    REQUIRE(Elems(buf) == V{'a', '=', 0x2192, ' ', '7'});
  }

  SUBCASE("narrow bytes above 0x7F widen without sign extension") {
    REQUIRE(npf_wsnprintf(buf, 8, "\xE9%c", '\xFF') == 2);
    REQUIRE(buf[0] == 0xE9);
    REQUIRE(buf[1] == 0xFF);
    REQUIRE(buf[2] == 0);
  }

  SUBCASE("truncates to bufsz - 1 elements, returns the full length") {
    REQUIRE(npf_wsnprintf(buf, 4, "%ls", L"abcdef") == 6);
    REQUIRE(Elems(buf) == V{'a', 'b', 'c'});
    REQUIRE(buf[4] == L'$');
  }

  SUBCASE("bufsz 1 holds only the terminator") {
    REQUIRE(npf_wsnprintf(buf, 1, "abc") == 3);
    REQUIRE(buf[0] == 0);
    REQUIRE(buf[1] == L'$');
  }

  SUBCASE("bufsz 0 writes nothing") {
    REQUIRE(npf_wsnprintf(buf, 0, "abc") == 3);
    REQUIRE(buf[0] == L'$');
  }

  SUBCASE("null buffer counts") {
    REQUIRE(npf_wsnprintf(nullptr, 0, "%ls%d", L"ab", 10) == 4);
  }
}
#endif
