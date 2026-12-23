// leafgen - translates the game's short functions into C++ (sf3_leaf_gen.inc).
//
// A function of up to --max-size bytes (256) is taken when it has no loops, uses only the integer,
// load/store, compare and scalar float instructions below, and calls only functions that start at
// a known address (directly or through a pointer). It may have a stack frame: the register save and
// restore helpers (__savegprlr_N, __restgprlr_N) are written out as the stores and loads they make.
// Each register value is an expression: used once, it is folded into its use; used more, it becomes
// a named constant. Loads are taken before any later store or call. The output follows the
// recompiler's semantics (64-bit registers, the physical-address offset on every load and store). A
// function that calls, has a frame or uses a saved register is "full": before each call and at its
// end it sets every register whose value differs from what ctx holds, so ctx matches the
// original's exactly; after a call the scratch registers are read back from ctx. A leaf function
// sets only r3 and f1 when it returns. Each function is checked against the recompiled code: the
// same calls and jumps.
//
// It reads only what the player's PC has after ReXGlue's code generator ran on their disc: the
// decoded executable, generated/retail (the recompiled code, codegen.partition.json and
// codegen.mmio.json), and our labels/ and src/. Function sizes come from the executable's .pdata.
// The output is byte for byte the same on every platform (and the same as the Python tool this
// replaces, tools/leafgen.py until 2026-12).

#include "leafgen.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace fs = std::filesystem;

namespace sf3::leafgen {
namespace {

constexpr uint32_t B = 0x82000000;

std::string hx(uint64_t v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(v));
  return buf;
}

int64_t sx(uint64_t v, int bits) {
  if (bits == 64) return static_cast<int64_t>(v);
  v &= (1ull << bits) - 1;
  return (v >> (bits - 1)) & 1 ? static_cast<int64_t>(v - (1ull << bits)) : static_cast<int64_t>(v);
}

// rlwinm masks are MASK(mb+32, me+32) over 64 bits (big-endian bit numbering).
uint64_t mask64(int mb, int me) {
  const int b = mb + 32, e = me + 32;
  const uint64_t lo = (1ull << (64 - b)) - 1, hi = ~((1ull << (63 - e)) - 1);
  return b <= e ? lo & hi : lo | hi;
}

std::string Hex8(uint32_t v) {
  char buf[12];
  std::snprintf(buf, sizeof(buf), "%08X", v);
  return buf;
}

bool IsUpperHex(char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'); }
bool IsLowerHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }
bool IsWord(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

// 8 hex digits at text[at] (upper or lower case as asked).
std::optional<uint32_t> Hex8At(std::string_view text, size_t at, bool upper) {
  if (at + 8 > text.size()) return std::nullopt;
  uint32_t v = 0;
  for (size_t i = 0; i < 8; ++i) {
    const char c = text[at + i];
    if (!(upper ? IsUpperHex(c) : IsLowerHex(c))) return std::nullopt;
    v = v << 4 | uint32_t(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
  }
  return v;
}

struct Reject {
  std::string why;
};

using Path = std::vector<int>;

struct Node {
  std::string fmt;
  std::vector<Node*> args;
  char kind = 'i';
  bool load = false, atom = false;
  int uses = 0, refs = 0;
  std::string name;  // empty: none
  long idx = 0;
  Path path;
  std::optional<uint64_t> v;
  Node* base = nullptr;
  int64_t k = 0;
};

bool IsConst(const Node* n) { return n->v.has_value(); }

// A Python dict of registers: keys keep the order they were first set in.
class Dict {
 public:
  Node* Get(const std::string& key) const {
    for (const auto& [k, v] : items_)
      if (k == key) return v;
    return nullptr;
  }
  bool Has(const std::string& key) const {
    for (const auto& [k, v] : items_)
      if (k == key) return true;
    return false;
  }
  void Set(const std::string& key, Node* value) {
    for (auto& [k, v] : items_) {
      if (k == key) {
        v = value;
        return;
      }
    }
    items_.emplace_back(key, value);
  }
  void Pop(const std::string& key) {
    for (auto it = items_.begin(); it != items_.end(); ++it) {
      if (it->first == key) {
        items_.erase(it);
        return;
      }
    }
  }
  bool Empty() const { return items_.empty(); }
  const std::vector<std::pair<std::string, Node*>>& Items() const { return items_; }
  std::vector<std::pair<std::string, Node*>> Sorted() const {
    auto s = items_;
    std::sort(s.begin(), s.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return s;
  }

 private:
  std::vector<std::pair<std::string, Node*>> items_;
};

struct Compare {
  std::string kind;
  Node* a;
  Node* b;
};
using Cr = std::map<int, Compare>;

struct Cond {
  std::string kind;
  Node* a;
  Node* b;
  int bit;
  bool want;
};

struct Stmt {
  enum Type { kStore, kIf, kCall, kRet, kTail } type = kStore;
  // store
  std::string fn;
  Node* ad = nullptr;
  Node* v = nullptr;
  // if
  Cond cond{};
  std::vector<Stmt> sub;
  Path path;
  // call, tail
  std::optional<uint32_t> target;
  Node* ctr = nullptr;
  uint32_t back = 0;
  // call, ret, tail
  Dict outs;
  long order = 0;
};

bool NeedsParens(const std::string& e) {
  int depth = 0;
  for (char c : e) {
    if (c == '(' || c == '[') ++depth;
    else if (c == ')' || c == ']') --depth;
    else if (c == ' ' && depth == 0) return true;
  }
  return !e.empty() && (e[0] == '-' || e[0] == '~');
}

const char* const kVolatile[] = {"r0",  "r3",  "r4",  "r5",  "r6",  "r7", "r8", "r9", "r10",
                                 "r11", "r12", "f0",  "f1",  "f2",  "f3", "f4", "f5", "f6",
                                 "f7",  "f8",  "f9",  "f10", "f11", "f12", "f13", "ctr"};

std::string CtxRef(const std::string& k) {
  return k == "lr" ? "ctx.lr" : "ctx." + k + "." + (k[0] == 'f' ? "f64" : "u64");
}

class Translator {
 public:
  Translator(const std::vector<uint8_t>& pe, const std::set<uint32_t>& symbols, bool plant,
             const std::map<uint32_t, std::string>& helpers)
      : pe_(pe), symbols_(symbols), plant_(plant), helpers_(helpers) {}

  bool want_full = false;
  std::set<uint32_t> tails;
  std::vector<std::string> called;
  int ncalls = 0;

  std::vector<Stmt> Run(uint32_t start, uint32_t size) {
    want_full = false;
    auto tree = Run1(start, size);
    if (full_) {
      want_full = true;
      tree = Run1(start, size);
    }
    return tree;
  }

  std::vector<std::string> Emit(std::vector<Stmt>& tree) {
    temp_ = 0;
    auto body = EmitBlock(tree, 1, Path{0});
    std::vector<std::string> head;
    for (const auto& [k, n] : inputs_)  // std::map: sorted by name, as Python's sorted()
      if (n->refs)
        head.push_back(std::string("  const ") + (k[0] == 'f' ? "double" : "uint64_t") + " " + k + " = " +
                       CtxRef(k) + ";");
    if (fp_) head.insert(head.begin(), "  ctx.fpscr.DisableFlushMode();");
    head.insert(head.end(), body.begin(), body.end());
    return head;
  }

 private:
  const std::vector<uint8_t>& pe_;
  const std::set<uint32_t>& symbols_;
  bool plant_;
  const std::map<uint32_t, std::string>& helpers_;

  std::deque<Node> pool_;
  uint32_t start_ = 0, end_ = 0;
  std::vector<Node*> nodes_;
  std::map<std::string, Node*> inputs_;
  bool fp_ = false, full_ = false;
  long order_ = 0;
  Path path_;
  int nblocks_ = 0, temp_ = 0;

  uint32_t Word(uint32_t a) const {
    const size_t o = size_t(a) - B;
    if (o + 4 > pe_.size()) throw Reject{"outside the image"};
    return uint32_t(pe_[o]) << 24 | uint32_t(pe_[o + 1]) << 16 | uint32_t(pe_[o + 2]) << 8 | pe_[o + 3];
  }

  std::vector<Stmt> Run1(uint32_t start, uint32_t size) {
    start_ = start;
    end_ = start + size;
    pool_.clear();
    nodes_.clear();
    inputs_.clear();
    fp_ = false;
    order_ = 0;
    tails.clear();
    path_ = Path{0};
    nblocks_ = 0;
    full_ = false;
    called.clear();
    ncalls = 0;
    Dict regs;
    Cr cr;
    return Block(start, regs, cr, nullptr, 0);
  }

  long Tick() { return order_++; }

  Node* Make(std::string fmt, std::vector<Node*> args, char kind, bool load, bool atom) {
    Node& n = pool_.emplace_back();
    n.fmt = std::move(fmt);
    n.args = std::move(args);
    n.kind = kind;
    n.load = load;
    n.atom = atom;
    return &n;
  }

  Node* New(Node* n) {
    n->idx = Tick();
    n->path = path_;
    nodes_.push_back(n);
    return n;
  }

  Node* Const(uint64_t v) {
    std::string e;
    if (v < 0x100000000ull) {
      e = hx(v);
    } else if (v >= 0xFFFFFFFF80000000ull) {
      // 0x80000000 alone is unsigned
      e = "K(-" + hx(0 - v) + (v == 0xFFFFFFFF80000000ull ? "ll" : "") + ")";
    } else {
      e = hx(v) + "ull";
    }
    Node* n = Make(e, {}, 'i', false, true);
    n->v = v;
    return n;
  }

  Node* RegKey(Dict& regs, const std::string& key, int r, bool fp) {
    if (Node* n = regs.Get(key)) return n;
    if (key == "lr") {
      full_ = true;
    } else if (fp) {
      if (!(1 <= r && r <= 13)) {
        if (r < 14) throw Reject{"reads f" + std::to_string(r)};
        full_ = true;
      }
    } else if (r != 1 && r != 13 && !(3 <= r && r <= 10)) {
      if (r < 14) throw Reject{"reads r" + std::to_string(r)};
      full_ = true;
    }
    auto it = inputs_.find(key);
    if (it == inputs_.end()) {
      Node* n = Make(key, {}, fp ? 'f' : 'i', false, true);
      n->path = Path{0};
      it = inputs_.emplace(key, n).first;
    }
    regs.Set(key, it->second);
    return it->second;
  }
  Node* Reg(Dict& regs, int r, bool fp = false) {
    return RegKey(regs, std::string(fp ? "f" : "r") + std::to_string(r), r, fp);
  }
  Node* Lr(Dict& regs) { return RegKey(regs, "lr", 0, false); }

  void SetR(Dict& regs, int r, Node* node, bool fp = false) {
    if (fp) {
      if (r >= 14) full_ = true;
    } else if (r == 2 || r == 13) {
      throw Reject{"writes r" + std::to_string(r)};
    } else if (r == 1 || r >= 14) {
      full_ = true;
    }
    regs.Set(std::string(fp ? "f" : "r") + std::to_string(r), node);
  }

  Node* Op(std::string fmt, std::vector<Node*> args, char kind = 'i', bool load = false) {
    for (Node* a : args) a->uses += 1;
    return New(Make(std::move(fmt), std::move(args), kind, load, false));
  }

  void Use(Node* n) { n->uses += 1; }

  Node* AddConst(Node* s, int64_t k) {
    if (IsConst(s)) return Const(*s->v + uint64_t(k));
    if (k == 0) return s;
    if (s->base) {  // (x + a) + b is x + (a + b)
      k = sx(uint64_t(s->k) + uint64_t(k), 64);
      s = s->base;
      if (k == 0) return s;
    }
    Node* n = Op(std::string("#0 ") + (k < 0 ? "-" : "+") + " " + hx(uint64_t(k < 0 ? -k : k)), {s});
    n->base = s;
    n->k = k;
    return n;
  }

  Node* Addr(Node* base, int64_t off) {
    if (!IsConst(base)) return AddConst(base, off);
    return Const((*base->v + uint64_t(off)) & 0xFFFFFFFF);
  }
  Node* Addr(Node* base, Node* off) { return Op("#0 + #1", {base, off}); }

  // ---- the instructions ------------------------------------------------------------------
  std::vector<Stmt> Block(uint32_t a, const Dict& regs_in, const Cr& cr_in, Node* ca, int depth) {
    if (depth > 6) throw Reject{"too many branches"};
    std::vector<Stmt> out;
    Dict regs = regs_in;
    Cr cr = cr_in;
    while (true) {
      if (!(start_ <= a && a < end_)) throw Reject{"runs past its end"};
      const uint32_t w = Word(a);
      const int op = int(w >> 26);
      const int rd = (w >> 21) & 31, ra = (w >> 16) & 31, rb = (w >> 11) & 31;
      const int64_t simm = sx(w & 0xFFFF, 16);
      const uint32_t uimm = w & 0xFFFF;
      const int xo = (w >> 1) & 0x3FF;
      const bool rc = w & 1;
      auto R = [&](int r) { return Reg(regs, r); };
      auto F = [&](int r) { return Reg(regs, r, true); };
      auto Ra0 = [&]() { return ra == 0 ? Const(0) : R(ra); };
      auto load = [&](const std::string& fn, Node* ad, char kind = 'i') {
        return Op(fn + "($0)", {ad}, kind, true);
      };
      auto store = [&](const std::string& fn, Node* ad, Node* v) {
        Use(ad);
        Use(v);
        Stmt s;
    s.type = Stmt::kStore;
        s.fn = fn;
        s.ad = ad;
        s.v = v;
        s.order = Tick();
        out.push_back(std::move(s));
      };
      auto record = [&](Node* n) {
        if (rc) cr[0] = {"s32", n, Const(0)};
      };
      auto setop = [&](int dst, const std::string& fmt, std::vector<Node*> args, bool fp = false) {
        Node* n = Op(fmt, std::move(args), fp ? 'f' : 'i');
        SetR(regs, dst, n, fp);
        return n;
      };
      uint32_t nxt = a + 4;
      if (op == 14) {
        SetR(regs, rd, ra == 0 ? Const(uint64_t(simm)) : AddConst(R(ra), simm));
      } else if (op == 15) {
        SetR(regs, rd, ra == 0 ? Const(uint64_t(simm * 65536)) : AddConst(R(ra), simm * 65536));
      } else if (op == 7) {
        Node* s = R(ra);
        if (IsConst(s)) SetR(regs, rd, Const(*s->v * uint64_t(simm)));
        else setop(rd, "#0 * " + Const(uint64_t(simm))->fmt, {s});
      } else if (op == 8) {  // subfic
        Node* s = R(ra);
        ca = Op("uint32_t(@0) <= " + hx(uint64_t(simm) & 0xFFFFFFFF), {s});
        setop(rd, Const(uint64_t(simm))->fmt + " - #0", {s});
      } else if (op == 12 || op == 13) {  // addic(.)
        Node* s = R(ra);
        ca = Op("uint32_t(@0) > " + hx(~uint64_t(simm) & 0xFFFFFFFF), {s});
        Node* n = AddConst(s, simm);
        SetR(regs, rd, n);
        if (op == 13) cr[0] = {"s32", n, Const(0)};
      } else if (op == 10 || op == 11) {
        if ((w >> 22) & 1) throw Reject{"bad compare"};
        std::string kind = std::string(op == 10 ? "u" : "s") + ((w >> 21) & 1 ? "64" : "32");
        Node* l = R(ra);
        cr[rd >> 2] = {kind, l, Const(op == 10 ? uint64_t(uimm) : uint64_t(simm))};
      } else if (op >= 24 && op <= 29) {
        Node* s = R(rd);
        const char sym = op <= 25 ? '|' : op <= 27 ? '^' : '&';
        const uint64_t imm = (op == 25 || op == 27 || op == 29) ? uint64_t(uimm) << 16 : uimm;
        Node* n;
        if (op <= 27 && imm == 0) {
          n = s;
        } else if (IsConst(s)) {
          n = Const(sym == '|' ? (*s->v | imm) : sym == '^' ? (*s->v ^ imm) : (*s->v & imm));
        } else {
          n = Op(std::string("#0 ") + sym + " " + hx(imm), {s});
        }
        SetR(regs, ra, n);
        if (op >= 28) cr[0] = {"s32", n, Const(0)};
      } else if (op == 21) {  // rlwinm
        const int sh = rb, mb = (w >> 6) & 31, me = (w >> 1) & 31;
        const uint64_t m = mask64(mb, me);
        std::string f;
        if (mb > me) {
          f = "Rotl32(@0, " + std::to_string(sh) + ") & " + hx(m) + "ull";
        } else if (sh == 0) {
          f = "#0 & " + hx(m);
          if (plant_ && m == 0xFF) f = "#0 & 0x7F";  // planted mistake 1
        } else if (mb == 0 && me == 31 - sh) {
          f = "Lo32(#0 << " + std::to_string(sh) + ")";
        } else if (me == 31 && sh == 32 - mb) {
          f = "Lo32(@0) >> " + std::to_string(mb);
        } else {
          f = "Rotl32(@0, " + std::to_string(sh) + ") & " + hx(m);
        }
        record(setop(ra, f, {R(rd)}));
      } else if (op == 20) {  // rlwimi
        const int sh = rb, mb = (w >> 6) & 31, me = (w >> 1) & 31;
        const uint64_t m = mask64(mb, me);
        Node* x = R(rd);
        Node* y = R(ra);
        record(setop(ra, "(Rotl32(@0, " + std::to_string(sh) + ") & " + hx(m) + "ull) | (#1 & " + hx(~m) + "ull)",
                     {x, y}));
      } else if (op == 32 || op == 34 || op == 40 || op == 42 || op == 48 || op == 50) {
        Node* ad = Addr(Ra0(), simm);
        if (op == 48 || op == 50) {
          fp_ = true;
          SetR(regs, rd, load(op == 48 ? "LF32" : "LF64", ad, 'f'), true);
        } else {
          SetR(regs, rd, load(op == 32 ? "L32" : op == 34 ? "L8" : op == 40 ? "L16" : "LS16", ad));
        }
      } else if (op == 36 || op == 38 || op == 44 || op == 52 || op == 54) {
        Node* ad = Addr(Ra0(), simm);
        if (op == 52 || op == 54) {
          fp_ = true;
          store(op == 52 ? "SF32" : "SF64", ad, F(rd));
        } else {
          store(op == 36 ? "S32" : op == 38 ? "S8" : "S16", ad, R(rd));
        }
      } else if (op == 37 || (op == 62 && (w & 3) == 1)) {  // stwu stdu
        if (ra == 0) throw Reject{"update form with r0"};
        Node* ad = Addr(R(ra), op == 37 ? simm : sx(w & 0xFFFC, 16));
        store(op == 37 ? "S32" : "S64", ad, R(rd));
        SetR(regs, ra, ad);
      } else if (op == 58 && (w & 3) == 0) {
        SetR(regs, rd, load("L64", Addr(Ra0(), sx(w & 0xFFFC, 16))));
      } else if (op == 62 && (w & 3) == 0) {
        Node* ad = Addr(Ra0(), sx(w & 0xFFFC, 16));
        store("S64", ad, R(rd));
      } else if (op == 31) {
        ca = X31(w, xo, rd, ra, rb, regs, cr, ca, rc, load, store, record, setop);
      } else if (op == 59 || op == 63) {
        fp_ = true;
        FpOp(w, op, rd, ra, rb, regs, cr, setop);
      } else if (op == 18) {  // b
        const int64_t d = sx(w & 0x3FFFFFC, 26);
        const uint32_t t = (w & 2) ? uint32_t(uint64_t(d) & 0xFFFFFFFF) : uint32_t((uint64_t(a) + uint64_t(d)) & 0xFFFFFFFF);
        auto h = helpers_.find(t);
        const std::string helper = h == helpers_.end() ? std::string() : h->second;
        if (w & 1) {
          if (!helper.empty() && helper.starts_with("__savegprlr_")) {
            Node* r1 = R(1);
            for (int k = std::stoi(helper.substr(12)); k < 32; ++k) {
              Node* ad = Addr(r1, -(8 * (32 - k) + 8));
              store("S64", ad, R(k));
            }
            Node* ad = Addr(r1, -8);
            store("S32", ad, R(12));
            regs.Set("lr", Const(uint64_t(a) + 4));
            called.push_back(helper);
            full_ = true;
          } else if (!helper.empty() || (start_ <= t && t < end_) || !symbols_.count(t)) {
            throw Reject{"calls " + (helper.empty() ? std::string("N") : helper)};
          } else {
            Call(out, regs, cr, t, nullptr, a + 4);
            ca = nullptr;
          }
        } else if (!helper.empty()) {
          if (!helper.starts_with("__restgprlr_")) throw Reject{"jumps to " + helper};
          Node* r1 = R(1);
          for (int k = std::stoi(helper.substr(12)); k < 32; ++k)
            SetR(regs, k, load("L64", Addr(r1, -(8 * (32 - k) + 8))));
          Node* r12 = load("L32", Addr(r1, -8));
          SetR(regs, 12, r12);
          regs.Set("lr", r12);
          called.push_back(helper);
          out.push_back(Ret(regs));
          return out;
        } else if (start_ <= t && t < end_) {
          if (t <= a) throw Reject{"loop"};
          nxt = t;
        } else {
          out.push_back(Tail(t, regs));
          return out;
        }
      } else if (op == 16) {  // bc
        if (w & 3) throw Reject{"bcl/absolute"};
        const uint32_t t = uint32_t((uint64_t(a) + uint64_t(sx(w & 0xFFFC, 16))) & 0xFFFFFFFF);
        auto cond = CondOf(rd, ra, cr);
        const bool inside = start_ <= t && t < end_;
        if (inside && t <= a) throw Reject{"loop"};
        if (!cond) {
          if (inside) {
            nxt = t;
          } else {
            out.push_back(Tail(t, regs));
            return out;
          }
        } else {
          out.push_back(Branch(*cond, [&] {
            if (inside) return Block(t, regs, cr, ca, depth + 1);
            std::vector<Stmt> v;
            v.push_back(Tail(t, regs));
            return v;
          }));
        }
      } else if (op == 19) {
        if (xo == 16 && !(w & 1)) {  // bclr
          auto cond = CondOf(rd, ra, cr);
          if (!cond) {
            out.push_back(Ret(regs));
            return out;
          }
          out.push_back(Branch(*cond, [&] {
            std::vector<Stmt> v;
            v.push_back(Ret(regs));
            return v;
          }));
        } else if (xo == 528) {  // bcctr(l)
          if (CondOf(rd, ra, cr)) throw Reject{"conditional bcctr"};
          if (!regs.Has("ctr")) throw Reject{"ctr not set"};
          if (w & 1) {
            Call(out, regs, cr, std::nullopt, regs.Get("ctr"), a + 4);
            ca = nullptr;
          } else {
            out.push_back(Tail(std::nullopt, regs));
            return out;
          }
        } else {
          throw Reject{"op 19/" + std::to_string(xo)};
        }
      } else {
        throw Reject{"op " + std::to_string(op)};
      }
      a = nxt;
    }
  }

  template <typename F>
  Stmt Branch(const Cond& cond, F&& sub) {
    const long order = Tick();
    nblocks_ += 1;
    Path outer = path_;
    path_.push_back(nblocks_);
    std::vector<Stmt> stmts = sub();
    Path path = path_;
    path_ = outer;
    Stmt s;
    s.type = Stmt::kIf;
    s.cond = cond;
    s.sub = std::move(stmts);
    s.order = order;
    s.path = std::move(path);
    return s;
  }

  template <typename Load, typename Store, typename Record, typename SetOp>
  Node* X31(uint32_t w, int xo, int rd, int ra, int rb, Dict& regs, Cr& cr, Node* ca, bool rc,
            Load& load, Store& store, Record& record, SetOp& setop) {
    (void)rc;
    auto R = [&](int r) { return Reg(regs, r); };
    auto F = [&](int r) { return Reg(regs, r, true); };
    auto Ra0 = [&]() { return ra == 0 ? Const(0) : R(ra); };
    if (xo == 266) {
      Node* x = R(ra);
      Node* y = R(rb);
      record(setop(rd, "#0 + #1", {x, y}));
    } else if (xo == 40) {
      Node* x = R(rb);
      Node* y = R(ra);
      record(setop(rd, "#0 - #1", {x, y}));
    } else if (xo == 28 || xo == 444 || xo == 316 || xo == 60 || xo == 412) {
      Node* n;
      if (xo == 444 && rd == rb) {
        n = R(rd);
        SetR(regs, ra, n);
      } else {
        const char* f = xo == 28 ? "#0 & #1" : xo == 444 ? "#0 | #1" : xo == 316 ? "#0 ^ #1" : xo == 60 ? "#0 & ~#1" : "#0 | ~#1";
        Node* x = R(rd);
        Node* y = R(rb);
        n = setop(ra, f, {x, y});
      }
      record(n);
    } else if (xo == 124 || xo == 476 || xo == 284) {
      Node* x = R(rd);
      Node* y = R(rb);
      record(setop(ra, std::string("~(#0 ") + (xo == 124 ? "|" : xo == 476 ? "&" : "^") + " #1)", {x, y}));
    } else if (xo == 104) {
      record(setop(rd, "0 - #0", {R(ra)}));
    } else if (xo == 954 || xo == 922 || xo == 986) {
      std::string f = xo == 954 ? "SX8(@0)" : xo == 922 ? "SX16(@0)" : "SX32(@0)";
      if (plant_ && xo == 954) f = "Lo8(@0)";  // planted mistake 2
      record(setop(ra, f, {R(rd)}));
    } else if (xo == 26) {
      record(setop(ra, "Clz32(@0)", {R(rd)}));
    } else if (xo == 24 || xo == 536) {
      Node* x = R(rd);
      Node* y = R(rb);
      record(setop(ra, std::string(xo == 24 ? "Slw" : "Srw") + "(@0, @1)", {x, y}));
    } else if (xo == 824) {  // srawi
      Node* s = R(rd);
      ca = Op("(int32_t(@0) < 0) & ((uint32_t(@0) & " + hx((1ull << rb) - 1) + ") != 0)", {s});
      record(setop(ra, "SX32(int32_t(@0) >> " + std::to_string(rb) + ")", {s}));
    } else if (xo == 136 || xo == 202) {  // subfe addze
      if (!ca) throw Reject{"carry not set"};
      Node* n;
      if (xo == 136) {
        Node* x = R(ra);
        Node* y = R(rb);
        n = setop(rd, "~#0 + #1 + #2", {x, y, ca});
      } else {
        n = setop(rd, "#0 + #1", {R(ra), ca});
      }
      ca = nullptr;
      record(n);
    } else if (xo == 235 || xo == 491 || xo == 459) {
      std::string f = xo == 235 ? "MulW" : xo == 491 ? "DivW" : "DivWU";
      if (plant_ && xo == 235) f = "MulWBad";  // planted mistake 3
      Node* x = R(ra);
      Node* y = R(rb);
      record(setop(rd, f + "(@0, @1)", {x, y}));
    } else if (xo == 0 || xo == 32) {
      if ((w >> 22) & 1) throw Reject{"bad compare"};
      std::string kind = std::string(xo == 32 ? "u" : "s") + ((w >> 21) & 1 ? "64" : "32");
      Node* x = R(ra);
      Node* y = R(rb);
      cr[rd >> 2] = {kind, x, y};
    } else if (xo == 23 || xo == 87 || xo == 279 || xo == 343 || xo == 21 || xo == 535 || xo == 599) {
      Node* base = Ra0();
      Node* off = R(rb);
      Node* ad = Addr(base, off);
      if (xo == 535 || xo == 599) {
        fp_ = true;
        SetR(regs, rd, load(xo == 535 ? "LF32" : "LF64", ad, 'f'), true);
      } else {
        SetR(regs, rd, load(xo == 23 ? "L32" : xo == 87 ? "L8" : xo == 279 ? "L16" : xo == 343 ? "LS16" : "L64", ad));
      }
    } else if (xo == 151 || xo == 215 || xo == 407 || xo == 149 || xo == 663 || xo == 727 || xo == 983) {
      Node* base = Ra0();
      Node* off = R(rb);
      Node* ad = Addr(base, off);
      if (xo == 663 || xo == 727 || xo == 983) {
        fp_ = true;
        Node* v = F(rd);
        if (xo == 983) v = Op("Lo32(Bits(@0))", {v});
        store(xo == 663 ? "SF32" : xo == 727 ? "SF64" : "S32", ad, v);
      } else {
        store(xo == 151 ? "S32" : xo == 215 ? "S8" : xo == 407 ? "S16" : "S64", ad, R(rd));
      }
    } else if (xo == 467 && ((w >> 11) & 0x3FF) == 0x120) {
      regs.Set("ctr", R(rd));
    } else if (xo == 467 && ((w >> 11) & 0x3FF) == 0x100) {  // mtlr
      regs.Set("lr", R(rd));
      full_ = true;
    } else if (xo == 339 && ((w >> 11) & 0x3FF) == 0x100) {  // mflr
      SetR(regs, rd, Lr(regs));
    } else {
      throw Reject{"op 31/" + std::to_string(xo)};
    }
    static const std::set<int> kNoRecord = {0,   32,  467, 339, 23,  87,  279, 343, 21,  535,
                                            599, 151, 215, 407, 149, 663, 727, 983};
    if (kNoRecord.count(xo) && (w & 1)) throw Reject{"record form"};
    return ca;
  }

  template <typename SetOp>
  void FpOp(uint32_t w, int op, int rd, int ra, int rb, Dict& regs, Cr& cr, SetOp& setop) {
    auto F = [&](int r) { return Reg(regs, r, true); };
    if (w & 1) throw Reject{"float record form"};
    const int xo10 = (w >> 1) & 0x3FF, xo5 = (w >> 1) & 31;
    if (op == 63 && xo10 == 72) {
      SetR(regs, rd, F(rb), true);
    } else if (op == 63 && xo10 == 12) {
      setop(rd, "double(float(@0))", {F(rb)}, true);
    } else if (op == 63 && (xo10 == 40 || xo10 == 264)) {
      setop(rd, xo10 == 40 ? "-#0" : "std::fabs(@0)", {F(rb)}, true);
    } else if (op == 63 && xo10 == 846) {  // fcfid
      setop(rd, "double(int64_t(Bits(@0)))", {F(rb)}, true);
    } else if (op == 63 && xo10 == 0) {
      Node* x = F(ra);
      Node* y = F(rb);
      cr[rd >> 2] = {"f64", x, y};
    } else if ((xo5 == 18 || xo5 == 20 || xo5 == 21 || xo5 == 25) && (op == 59 || xo10 == xo5 || xo5 == 25)) {
      Node* b_ = xo5 == 25 ? F((w >> 6) & 31) : F(rb);
      const std::string e = std::string("#0 ") + (xo5 == 18 ? "/" : xo5 == 20 ? "-" : xo5 == 21 ? "+" : "*") + " #1";
      Node* x = F(ra);
      setop(rd, op == 59 ? "double(float(" + e + "))" : e, {x, b_}, true);
    } else {
      throw Reject{"float op " + std::to_string(op) + "/" + std::to_string(xo10)};
    }
  }

  std::optional<Cond> CondOf(int bo, int bi, const Cr& cr) {
    if ((bo & 0x14) == 0x14) return std::nullopt;
    if (!(bo & 4)) throw Reject{"ctr branch"};
    const int field = bi >> 2, bit = bi & 3;
    if (bit == 3) throw Reject{"summary overflow bit"};
    auto it = cr.find(field);
    if (it == cr.end()) throw Reject{"compare not seen"};
    const Compare& c = it->second;
    Use(c.a);
    Use(c.b);
    return Cond{c.kind, c.a, c.b, bit, bool(bo & 8)};
  }

  // every register whose value is not what ctx holds
  Dict Dirty(const Dict& regs) {
    Dict out;
    for (const auto& [k, v] : regs.Items()) {
      if (k.find(':') != std::string::npos) continue;
      Node* held;
      if (regs.Has("c:" + k)) {
        held = regs.Get("c:" + k);
      } else {
        auto it = inputs_.find(k);
        held = it == inputs_.end() ? nullptr : it->second;
      }
      if (v != held) out.Set(k, v);
    }
    return out;
  }

  Node* Input(const std::string& k) {
    auto it = inputs_.find(k);
    return it == inputs_.end() ? nullptr : it->second;
  }

  void Call(std::vector<Stmt>& out, Dict& regs, Cr& cr, std::optional<uint32_t> target, Node* ctr, uint32_t back) {
    full_ = true;
    if (!target) {
      called.push_back("indirect");
    } else {
      called.push_back("sub_" + Hex8(*target));
      tails.insert(*target);
    }
    ncalls += 1;
    Dict outs = Dirty(regs);
    outs.Pop("lr");
    for (const auto& [k, v] : outs.Items()) Use(v);
    if (ctr) Use(ctr);
    Stmt s;
    s.type = Stmt::kCall;
    s.target = target;
    s.ctr = ctr;
    s.outs = outs;
    s.back = back;
    s.order = Tick();
    out.push_back(std::move(s));
    for (const auto& [k, v] : outs.Items()) regs.Set("c:" + k, v);
    Node* lr = Const(back);
    regs.Set("lr", lr);
    regs.Set("c:lr", lr);
    for (const char* kc : kVolatile) {  // what the callee left: read from ctx right after the call
      const std::string k = kc;
      Node* n = New(Make("ctx." + k + "." + (k[0] == 'f' ? "f64" : "u64"), {}, k[0] == 'f' ? 'f' : 'i', true, false));
      regs.Set(k, n);
      regs.Set("c:" + k, n);
    }
    for (int f : {0, 1, 5, 6, 7}) cr.erase(f);
  }

  Stmt Ret(Dict& regs) {
    Stmt s;
    s.type = Stmt::kRet;
    if (want_full) {
      s.outs = Dirty(regs);
    } else {
      for (const auto& [k, v] : regs.Items())
        if ((k == "r3" || k == "f1") && v != Input(k)) s.outs.Set(k, v);
    }
    for (const auto& [k, v] : s.outs.Items()) Use(v);
    s.order = Tick();
    return s;
  }

  Stmt Tail(std::optional<uint32_t> target, Dict& regs) {
    Dict outs;
    if (want_full) {
      const Dict dirty = Dirty(regs);
      for (const auto& [k, v] : dirty.Items())
        if (k != "ctr") outs.Set(k, v);
    }
    for (const auto& [k, v] : regs.Items()) {
      if (want_full || k == "ctr" || k == "lr" || k.find(':') != std::string::npos || v == Input(k)) continue;
      const int n = std::stoi(k.substr(1));
      if ((k[0] == 'r' && (n == 0 || (3 <= n && n <= 12))) || (k[0] == 'f' && n <= 13)) outs.Set(k, v);
    }
    for (const auto& [k, v] : outs.Items()) Use(v);
    Stmt s;
    s.type = Stmt::kTail;
    if (!target) {
      Node* ctr = regs.Get("ctr");
      Use(ctr);
      s.ctr = ctr;
      s.outs = outs;
      s.order = Tick();
      return s;
    }
    if (!symbols_.count(*target)) throw Reject{"jumps to " + Hex8(*target) + ", not a function start"};
    tails.insert(*target);
    s.target = target;
    s.outs = outs;
    s.order = Tick();
    return s;
  }

  // ---- emission ----------------------------------------------------------------------------
  std::string Render(Node* n, char mode = '@') {
    if (!n->name.empty() || n->atom) {
      n->refs += 1;
      const std::string& e = !n->name.empty() ? n->name : n->fmt;
      if (mode == '$' && IsConst(n)) return hx(*n->v & 0xFFFFFFFF);
      return mode == '#' && NeedsParens(e) ? "(" + e + ")" : e;
    }
    n->refs += 1;
    std::string e;
    const std::string& f = n->fmt;
    for (size_t i = 0; i < f.size(); ++i) {
      const char c = f[i];
      if ((c == '@' || c == '#' || c == '$') && i + 1 < f.size() && f[i + 1] >= '0' && f[i + 1] <= '9') {
        e += Render(n->args[size_t(f[i + 1] - '0')], c);
        ++i;
      } else {
        e += c;
      }
    }
    return mode == '#' && NeedsParens(e) ? "(" + e + ")" : e;
  }

  void Declare(std::vector<std::string>& out, const std::string& pad, Node* n) {
    for (Node* a : n->args)
      if (!(!a->name.empty() || a->atom) && a->uses > 1) Declare(out, pad, a);
    temp_ += 1;
    const std::string e = Render(n);
    n->refs -= 1;
    n->name = "v" + std::to_string(temp_);
    out.push_back(pad + "const " + (n->kind == 'f' ? "double" : "uint64_t") + " " + n->name + " = " + e + ";");
  }

  static bool PrefixOf(const Path& prefix, const Path& path) {
    if (prefix.size() > path.size()) return false;
    return std::equal(prefix.begin(), prefix.end(), path.begin());
  }

  void Walk(std::vector<std::string>& out, const std::string& pad, Node* n) {
    if (!n->name.empty() || n->atom) return;
    for (Node* a : n->args) Walk(out, pad, a);
    if (n->uses > 1) Declare(out, pad, n);
  }

  // values still needed that hold a load must be read before a store or a branch; before a
  // branch, values used more than once get their name here, in the scope they belong to
  void Prepare(std::vector<std::string>& out, const std::string& pad, const std::vector<Node*>& roots, long order,
               const Path& path, bool before_store, bool branch = false) {
    if (before_store) {
      for (Node* n : nodes_) {
        if (n->idx < order && n->name.empty() && !n->atom && n->refs < n->uses &&
            (n->load || (branch && n->uses > 1)) && PrefixOf(n->path, path))
          Declare(out, pad, n);
      }
    }
    // values used more than once get a name before their first use
    for (Node* r : roots) Walk(out, pad, r);
  }

  static std::vector<Node*> Values(const Dict& d) {
    std::vector<Node*> v;
    for (const auto& [k, n] : d.Items()) v.push_back(n);
    return v;
  }

  std::vector<std::string> EmitBlock(std::vector<Stmt>& stmts, int ind, const Path& path) {
    std::vector<std::string> out;
    const std::string pad(size_t(2 * ind), ' ');
    for (Stmt& st : stmts) {
      switch (st.type) {
        case Stmt::kStore:
          Prepare(out, pad, {st.ad, st.v}, st.order, path, true);
          {
            const std::string ad = Render(st.ad, '$');
            out.push_back(pad + st.fn + "(" + ad + ", " + Render(st.v) + ");");
          }
          break;
        case Stmt::kIf: {
          Prepare(out, pad, {st.cond.a, st.cond.b}, st.order, path, true, true);
          out.push_back(pad + "if (" + CondExpr(st.cond) + ") {");
          auto sub = EmitBlock(st.sub, ind + 1, st.path);
          out.insert(out.end(), sub.begin(), sub.end());
          out.push_back(pad + "}");
          break;
        }
        case Stmt::kCall: {
          auto roots = Values(st.outs);
          if (st.ctr) roots.push_back(st.ctr);
          Prepare(out, pad, roots, st.order, path, true);
          if (st.ctr && !st.outs.Empty() && !(!st.ctr->name.empty() || st.ctr->atom)) Declare(out, pad, st.ctr);
          for (const auto& [k, v] : st.outs.Sorted()) out.push_back(pad + CtxRef(k) + " = " + Render(v) + ";");
          out.push_back(pad + "ctx.lr = " + hx(st.back) + ";");
          if (!st.target) out.push_back(pad + "Indirect(ctx, base, " + Render(st.ctr) + ");");
          else out.push_back(pad + "sub_" + Hex8(*st.target) + "(ctx, base);");
          break;
        }
        case Stmt::kRet:
          Prepare(out, pad, Values(st.outs), st.order, path, want_full);
          for (const auto& [k, v] : st.outs.Sorted()) out.push_back(pad + CtxRef(k) + " = " + Render(v) + ";");
          out.push_back(pad + "return;");
          break;
        case Stmt::kTail: {
          auto roots = Values(st.outs);
          if (st.ctr) roots.push_back(st.ctr);
          Prepare(out, pad, roots, st.order, path, want_full);
          if (st.ctr && !st.outs.Empty() && !(!st.ctr->name.empty() || st.ctr->atom))
            Declare(out, pad, st.ctr);  // read the target before the registers change
          for (const auto& [k, v] : st.outs.Sorted()) out.push_back(pad + CtxRef(k) + " = " + Render(v) + ";");
          if (!st.target) out.push_back(pad + "return Indirect(ctx, base, " + Render(st.ctr) + ");");
          else out.push_back(pad + "return sub_" + Hex8(*st.target) + "(ctx, base);");
          break;
        }
      }
    }
    return out;
  }

  std::string CondExpr(const Cond& c) {
    static const char* kWant[] = {"<", ">", "=="};
    static const char* kNot[] = {">=", "<=", "!="};
    if (c.kind == "f64") {
      const std::string l = Render(c.a, '#');
      const std::string e = l + " " + kWant[c.bit] + " " + Render(c.b, '#');
      return c.want ? e : "!(" + e + ")";
    }
    const std::string cast = c.kind == "s32" ? "int32_t" : c.kind == "u32" ? "uint32_t" : c.kind == "s64" ? "int64_t" : "";
    const std::string L = cast.empty() ? Render(c.a, '#') : cast + "(" + Render(c.a) + ")";
    std::string Rr;
    if (IsConst(c.b)) {
      const uint64_t raw = *c.b->v;
      if (c.kind == "s32" || c.kind == "s64") {
        const int64_t v = sx(raw, c.kind == "s32" ? 32 : 64);
        Rr = v >= 0 ? hx(uint64_t(v)) : "-" + hx(0 - uint64_t(v));
      } else {
        Rr = hx(c.kind == "u32" ? raw & 0xFFFFFFFF : raw);
      }
    } else {
      Rr = cast.empty() ? Render(c.b, '#') : cast + "(" + Render(c.b) + ")";
    }
    return L + " " + (c.want ? kWant : kNot)[c.bit] + " " + Rr;
  }
};

// ---- the inputs --------------------------------------------------------------------------------

// A path as UTF-8, for messages (fs::path::string() can fail on Windows).
std::string Text(const fs::path& p) {
  const auto s = p.u8string();
  return std::string(s.begin(), s.end());
}

bool ReadFile(const fs::path& path, std::string& out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  out.assign(std::istreambuf_iterator<char>(f), {});
  return true;
}

// The lines of a text file, as Python reads them (universal newlines, without the line end).
std::vector<std::string> Lines(const std::string& text) {
  std::vector<std::string> lines;
  std::string cur;
  for (size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    if (c == '\r' || c == '\n') {
      lines.push_back(cur);
      cur.clear();
      if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
    } else {
      cur += c;
    }
  }
  if (!cur.empty()) lines.push_back(cur);
  return lines;
}

std::vector<std::string> Split(const std::string& s, char sep) {
  std::vector<std::string> out;
  size_t at = 0;
  while (true) {
    const size_t next = s.find(sep, at);
    out.push_back(s.substr(at, next - at));
    if (next == std::string::npos) break;
    at = next + 1;
  }
  return out;
}

// A small JSON reader: enough for the code generator's files.
struct Json {
  std::variant<std::nullptr_t, bool, double, std::string, std::vector<Json>, std::map<std::string, Json>> value;
  const Json* Get(const std::string& key) const {
    auto* o = std::get_if<std::map<std::string, Json>>(&value);
    if (!o) return nullptr;
    auto it = o->find(key);
    return it == o->end() ? nullptr : &it->second;
  }
};

class JsonParser {
 public:
  explicit JsonParser(std::string_view s) : s_(s) {}
  std::optional<Json> Parse() {
    auto v = Value();
    Skip();
    if (!v || at_ != s_.size()) return std::nullopt;
    return v;
  }

 private:
  std::string_view s_;
  size_t at_ = 0;
  void Skip() {
    while (at_ < s_.size() && IsSpace(s_[at_])) ++at_;
  }
  std::optional<std::string> String() {
    if (at_ >= s_.size() || s_[at_] != '"') return std::nullopt;
    ++at_;
    std::string out;
    while (at_ < s_.size() && s_[at_] != '"') {
      char c = s_[at_++];
      if (c == '\\' && at_ < s_.size()) {
        const char e = s_[at_++];
        switch (e) {
          case 'n': c = '\n'; break;
          case 't': c = '\t'; break;
          case 'r': c = '\r'; break;
          case 'b': c = '\b'; break;
          case 'f': c = '\f'; break;
          case 'u': {
            if (at_ + 4 > s_.size()) return std::nullopt;
            const unsigned cp = unsigned(std::stoul(std::string(s_.substr(at_, 4)), nullptr, 16));
            at_ += 4;
            if (cp < 0x80) {
              out += char(cp);
            } else if (cp < 0x800) {
              out += char(0xC0 | cp >> 6);
              out += char(0x80 | (cp & 0x3F));
            } else {
              out += char(0xE0 | cp >> 12);
              out += char(0x80 | ((cp >> 6) & 0x3F));
              out += char(0x80 | (cp & 0x3F));
            }
            continue;
          }
          default: c = e;
        }
      }
      out += c;
    }
    if (at_ >= s_.size()) return std::nullopt;
    ++at_;
    return out;
  }
  std::optional<Json> Value() {
    Skip();
    if (at_ >= s_.size()) return std::nullopt;
    const char c = s_[at_];
    Json j;
    if (c == '{') {
      ++at_;
      std::map<std::string, Json> o;
      Skip();
      if (at_ < s_.size() && s_[at_] == '}') {
        ++at_;
        j.value = std::move(o);
        return j;
      }
      while (true) {
        Skip();
        auto key = String();
        if (!key) return std::nullopt;
        Skip();
        if (at_ >= s_.size() || s_[at_++] != ':') return std::nullopt;
        auto v = Value();
        if (!v) return std::nullopt;
        o[*key] = std::move(*v);
        Skip();
        if (at_ < s_.size() && s_[at_] == ',') {
          ++at_;
          continue;
        }
        if (at_ < s_.size() && s_[at_] == '}') {
          ++at_;
          break;
        }
        return std::nullopt;
      }
      j.value = std::move(o);
    } else if (c == '[') {
      ++at_;
      std::vector<Json> a;
      Skip();
      if (at_ < s_.size() && s_[at_] == ']') {
        ++at_;
        j.value = std::move(a);
        return j;
      }
      while (true) {
        auto v = Value();
        if (!v) return std::nullopt;
        a.push_back(std::move(*v));
        Skip();
        if (at_ < s_.size() && s_[at_] == ',') {
          ++at_;
          continue;
        }
        if (at_ < s_.size() && s_[at_] == ']') {
          ++at_;
          break;
        }
        return std::nullopt;
      }
      j.value = std::move(a);
    } else if (c == '"') {
      auto s = String();
      if (!s) return std::nullopt;
      j.value = std::move(*s);
    } else if (s_.substr(at_, 4) == "true") {
      at_ += 4;
      j.value = true;
    } else if (s_.substr(at_, 5) == "false") {
      at_ += 5;
      j.value = false;
    } else if (s_.substr(at_, 4) == "null") {
      at_ += 4;
      j.value = nullptr;
    } else {
      const size_t from = at_;
      while (at_ < s_.size() && (std::isdigit(static_cast<unsigned char>(s_[at_])) || s_[at_] == '-' ||
                                 s_[at_] == '+' || s_[at_] == '.' || s_[at_] == 'e' || s_[at_] == 'E'))
        ++at_;
      if (from == at_) return std::nullopt;
      j.value = std::stod(std::string(s_.substr(from, at_ - from)));
    }
    return j;
  }
};

// Python's int(text, 16): an optional 0x.
std::optional<uint32_t> ParseHex(std::string s) {
  if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s = s.substr(2);
  if (s.empty() || s.size() > 8) return std::nullopt;
  uint32_t v = 0;
  for (char c : s) {
    if (!std::isxdigit(static_cast<unsigned char>(c))) return std::nullopt;
    v = v << 4 | uint32_t(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
  }
  return v;
}

struct Section {
  std::string name;
  uint32_t lo, hi;
};

// The decoded executable's sections (file offset = address - 0x82000000).
std::vector<Section> Sections(const std::vector<uint8_t>& d) {
  auto u16 = [&](size_t o) { return o + 2 <= d.size() ? uint32_t(d[o] | d[o + 1] << 8) : 0u; };
  auto u32 = [&](size_t o) {
    return o + 4 <= d.size() ? uint32_t(d[o] | d[o + 1] << 8 | d[o + 2] << 16 | uint32_t(d[o + 3]) << 24) : 0u;
  };
  std::vector<Section> out;
  const size_t e = u32(0x3C);
  const uint32_t n = u16(e + 6), opt = u16(e + 20);
  for (uint32_t i = 0; i < n; ++i) {
    const size_t o = e + 24 + opt + 40 * size_t(i);
    if (o + 40 > d.size()) break;
    std::string name(reinterpret_cast<const char*>(&d[o]), 8);
    while (!name.empty() && name.back() == '\0') name.pop_back();
    const uint32_t vs = u32(o + 8), va = u32(o + 12);
    out.push_back({name, B + va, B + va + vs});
  }
  return out;
}

// Function starts from the code generator's partition (all the code it translated), sizes from
// .pdata when known, else up to the next start; those in .text.
std::optional<std::map<uint32_t, uint32_t>> Functions(const std::vector<uint8_t>& pe, const Json& partition,
                                                       std::string& err) {
  const auto sections = Sections(pe);
  const Section* pdata = nullptr;
  for (const auto& s : sections)
    if (s.name == ".pdata") {
      pdata = &s;
      break;
    }
  if (!pdata) {
    err = "the executable has no .pdata";
    return std::nullopt;
  }
  std::map<uint32_t, uint32_t> sizes;
  for (uint32_t o = pdata->lo - B; o < pdata->hi - B && size_t(o) + 8 <= pe.size(); o += 8) {
    const uint32_t begin = uint32_t(pe[o]) << 24 | uint32_t(pe[o + 1]) << 16 | uint32_t(pe[o + 2]) << 8 | pe[o + 3];
    const uint32_t packed =
        uint32_t(pe[o + 4]) << 24 | uint32_t(pe[o + 5]) << 16 | uint32_t(pe[o + 6]) << 8 | pe[o + 7];
    if (begin == 0) break;
    sizes[begin] = ((packed >> 8) & 0x3FFFFF) * 4;
  }
  const Json* assignments = partition.Get("assignments");
  auto* map = assignments ? std::get_if<std::map<std::string, Json>>(&assignments->value) : nullptr;
  if (!map) {
    err = "codegen.partition.json has no assignments";
    return std::nullopt;
  }
  std::vector<uint32_t> starts;
  for (const auto& [k, v] : *map) {
    auto a = ParseHex(k);
    if (!a) {
      err = "codegen.partition.json: bad address " + k;
      return std::nullopt;
    }
    starts.push_back(*a);
  }
  std::sort(starts.begin(), starts.end());
  auto section_of = [&](uint32_t a) -> std::string {
    for (const auto& s : sections)
      if (s.lo <= a && a < s.hi) return s.name;
    return {};
  };
  std::map<uint32_t, uint32_t> out;
  for (size_t i = 0; i < starts.size(); ++i) {
    const uint32_t a = starts[i];
    const uint32_t nxt = i + 1 < starts.size() ? starts[i + 1] : a + 4;
    auto it = sizes.find(a);
    const uint32_t size = it != sizes.end() && it->second ? it->second : nxt - a;
    if (section_of(a) == ".text") out[a] = size;
  }
  return out;
}

// The files Python's glob("<dir>/**/*.*", recursive=True) finds: no hidden files or folders.
void SourceFiles(const fs::path& dir, std::vector<fs::path>& out) {
  std::error_code ec;
  std::vector<fs::directory_entry> entries;
  for (const auto& e : fs::directory_iterator(dir, ec)) entries.push_back(e);
  std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.path() < b.path(); });
  for (const auto& e : entries) {
    const std::string name = Text(e.path().filename());
    if (name.empty() || name[0] == '.') continue;
    if (e.is_directory(ec)) SourceFiles(e.path(), out);
    else if (name.find('.') != std::string::npos) out.push_back(e.path());
  }
}

// "sub_" and 8 upper-case hex digits, anywhere.
void SubNames(std::string_view text, std::set<uint32_t>& out) {
  for (size_t at = text.find("sub_"); at != std::string_view::npos; at = text.find("sub_", at + 1))
    if (auto v = Hex8At(text, at + 4, true)) out.insert(*v);
}

// Longer functions taken as well, with their own line limit: scene code found by the game-state
// reader (MSOrganize_Draw, MissionDetail_Update, AGApp_Frame).
const std::map<uint32_t, int> kLarger = {{0x8215D0E8, 1000}, {0x82162BC8, 1000}, {0x82177870, 1000},
    // World map, title and party select functions without loops.
    {0x8212F340, 2000}, {0x8212FBC8, 2000}, {0x82130208, 2000}, {0x82130C80, 2000},
    {0x82131108, 2000}, {0x82132F28, 2000}, {0x82133478, 2000},
    {0x82134E00, 2000}, {0x821361A8, 2000}, {0x82136F48, 2000}, {0x82137710, 2000},
    {0x8213C240, 2000}, {0x8213F128, 2000}, {0x82140558, 2000}, {0x821406E0, 2000},
    {0x82145A40, 2000}, {0x82146378, 2000}, {0x821465C0, 2000},
    {0x8214F828, 2000}, {0x82159378, 2000}, {0x82159DC0, 2000}, {0x8215AD38, 2000},
    {0x821735B8, 2000},
};

// Hooks made by a macro from a bare address (sf3_d3dcount.cpp's counting hooks).
void CountedHookNames(std::string_view text, std::set<uint32_t>& out) {
  constexpr std::string_view kPre = "SF3_D3D_COUNTED(";
  for (size_t at = text.find(kPre); at != std::string_view::npos; at = text.find(kPre, at + 1))
    if (auto v = Hex8At(text, at + kPre.size(), true)) out.insert(*v);
}

// A hook source with this line only calls the functions it names without defining them, so those
// can still be generated (a mention anywhere else keeps a function out).
constexpr std::string_view kLeafCallsMark = "leafgen: calls only";

// In such a file, the functions it defines, hooks or wraps.
void DefinedSubNames(std::string_view text, std::set<uint32_t>& out) {
  for (std::string_view pre : {"__imp__sub_", "REX_HOOK_RAW(sub_", "SF3_HOOKED(sub_", "void sub_"})
    for (size_t at = text.find(pre); at != std::string_view::npos; at = text.find(pre, at + 1))
      if (auto v = Hex8At(text, at + pre.size(), true)) out.insert(*v);
}

// Text with every "//" comment removed (to the end of its line).
std::string StripComments(std::string_view s) {
  std::string out;
  for (size_t i = 0; i < s.size();) {
    if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '/') {
      while (i < s.size() && s[i] != '\n') ++i;
    } else {
      out += s[i++];
    }
  }
  return out;
}

struct Generated {
  std::set<uint32_t> symbols;
  std::map<uint32_t, std::string> bodies;
  std::map<uint32_t, std::string> helpers;  // register save/restore helpers, by address
};

// "__" and word characters at text[at], followed by "(ctx, base)": the name's end, or npos.
size_t HelperCallAt(std::string_view text, size_t at) {
  if (text.substr(at, 2) != "__") return std::string_view::npos;
  size_t e = at + 2;
  while (e < text.size() && IsWord(text[e])) ++e;
  if (e == at + 2 || text.substr(e, 11) != "(ctx, base)") return std::string_view::npos;
  return e;
}

void ScanGenerated(const std::string& text, Generated& g) {
  std::string_view t(text);
  const std::string_view kDef = "DEFINE_REX_FUNC(sub_";
  for (size_t at = t.find(kDef); at != std::string_view::npos; at = t.find(kDef, at + 1)) {
    auto a = Hex8At(t, at + kDef.size(), true);
    if (a && t.substr(at + kDef.size() + 8, 1) == ")") g.symbols.insert(*a);
  }
  // DEFINE_REX_FUNC\(sub_([0-9A-F]{8})\) \{(.*?)\n\}
  for (size_t at = t.find(kDef); at != std::string_view::npos;) {
    auto a = Hex8At(t, at + kDef.size(), true);
    const size_t open = at + kDef.size() + 8;
    if (a && t.substr(open, 3) == ") {") {
      const size_t body = open + 3;
      const size_t close = t.find("\n}", body);
      if (close != std::string_view::npos) {
        g.bodies[*a] = std::string(t.substr(body, close - body));
        at = t.find(kDef, close + 2);
        continue;
      }
    }
    at = t.find(kDef, at + 1);
  }
  // // bl? 0x([0-9a-f]{8})\n(?:\s*ctx\.lr = \w+;\n)?\s*(__\w+)\(ctx, base\)
  for (size_t at = t.find("// b"); at != std::string_view::npos;) {
    size_t q = at + 4;
    if (q < t.size() && t[q] == 'l') ++q;
    std::optional<uint32_t> target;
    if (t.substr(q, 3) == " 0x") target = Hex8At(t, q + 3, false);
    size_t matched_end = std::string_view::npos;
    std::string name;
    if (target && t.substr(q + 11, 1) == "\n") {
      const size_t after = q + 12;
      auto try_call = [&](size_t p) {
        while (p < t.size() && IsSpace(t[p])) ++p;
        const size_t e = HelperCallAt(t, p);
        if (e == std::string_view::npos) return false;
        name = std::string(t.substr(p, e - p));
        matched_end = e + 11;
        return true;
      };
      // with the optional "ctx.lr = x;" line
      size_t p = after;
      while (p < t.size() && IsSpace(t[p])) ++p;
      bool with_lr = false;
      if (t.substr(p, 9) == "ctx.lr = ") {
        size_t e = p + 9;
        while (e < t.size() && IsWord(t[e])) ++e;
        if (e > p + 9 && t.substr(e, 2) == ";\n") with_lr = try_call(e + 2);
      }
      if (!with_lr) try_call(after);
    }
    if (matched_end != std::string_view::npos) {
      g.helpers[*target] = name;
      at = t.find("// b", matched_end);
    } else {
      at = t.find("// b", at + 1);
    }
  }
}

struct Translation {
  uint32_t a, n;
  std::vector<std::string> body;
  int kind;
  std::vector<uint32_t> tails;
  bool full;
  std::vector<std::string> called;
  bool ind;
};

}  // namespace

std::string Run(const Options& opts) {
  const fs::path gen = opts.root / "generated" / "retail";
  std::vector<uint8_t> pe;
  {
    std::string bytes;
    if (!ReadFile(opts.pe, bytes)) return "cannot read " + Text(opts.pe);
    pe.assign(bytes.begin(), bytes.end());
  }
  std::string text, err;
  if (!ReadFile(gen / "codegen.partition.json", text)) return "cannot read codegen.partition.json in " + Text(gen);
  auto partition = JsonParser(text).Parse();
  if (!partition) return "codegen.partition.json is not JSON";
  auto funcs = Functions(pe, *partition, err);
  if (!funcs) return err;

  Generated g;
  std::vector<fs::path> cpp;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(gen, ec))
    if (e.path().extension() == ".cpp") cpp.push_back(e.path());
  std::sort(cpp.begin(), cpp.end());
  if (cpp.empty()) return "no generated code in " + Text(gen);
  for (const auto& p : cpp) {
    if (!ReadFile(p, text)) return "cannot read " + Text(p);
    ScanGenerated(text, g);
  }

  std::set<uint32_t> taken;
  if (!ReadFile(opts.root / "labels" / "retail_native.tsv", text)) return "cannot read labels/retail_native.tsv";
  for (const auto& l : Lines(text)) {
    auto a = Hex8At(l, 0, true);
    if (a && l.size() > 8 && l[8] == '\t' && l.find("tools/leafgen") == std::string::npos)  // not its own rows
      taken.insert(*a);
  }
  std::vector<fs::path> sources;
  SourceFiles(opts.root / "src", sources);
  for (const auto& p : sources) {
    if (p.filename() == "sf3_leaf_gen.inc") continue;
    if (!ReadFile(p, text)) return "cannot read " + Text(p);
    if (text.find(kLeafCallsMark) != std::string::npos) DefinedSubNames(text, taken);
    else SubNames(text, taken);
    CountedHookNames(text, taken);
  }
  if (!ReadFile(gen / "codegen.mmio.json", text)) return "cannot read codegen.mmio.json in " + Text(gen);
  auto mmio = JsonParser(text).Parse();
  if (!mmio) return "codegen.mmio.json is not JSON";
  for (const char* key : {"guarded", "matched", "declared"}) {
    const Json* list = mmio->Get(key);
    auto* arr = list ? std::get_if<std::vector<Json>>(&list->value) : nullptr;
    if (!arr) continue;
    for (const Json& e : *arr) {
      const Json* f = e.Get("function");
      auto* s = f ? std::get_if<std::string>(&f->value) : nullptr;
      if (!s) continue;
      if (auto a = ParseHex(*s)) taken.insert(*a);
    }
  }
  std::map<uint32_t, std::string> names;
  if (!ReadFile(opts.root / "labels" / "retail_labels.tsv", text)) return "cannot read labels/retail_labels.tsv";
  for (const auto& l : Lines(text)) {
    const auto f = Split(l, '\t');
    if (f.size() > 2 && f[0].size() == 8)  // [0-9A-F]{8}
      if (auto a = Hex8At(f[0], 0, true)) names[*a] = f[1];
  }

  Translator t(pe, g.symbols, opts.plant, g.helpers);
  std::vector<Translation> done;
  std::vector<std::pair<std::string, int>> reasons;  // in the order first seen
  for (const auto& [a, n] : *funcs) {
    const auto larger = kLarger.find(a);
    if (taken.count(a) || !g.symbols.count(a) || (int(n) > opts.max_size && larger == kLarger.end()) ||
        n < 4)
      continue;
    try {
      auto tree = t.Run(a, n);
      auto body = t.Emit(tree);
      const int max_lines = larger != kLarger.end() ? larger->second : opts.max_lines;
      if (t.want_full && int(body.size()) > max_lines) throw Reject{"too long"};
      bool ind = false;
      for (const auto& l : body) ind = ind || l.find("Indirect(") != std::string::npos;
      const int kind = t.ncalls ? 2 : (t.tails.empty() && !ind) ? 1 : 0;
      std::vector<std::string> called = t.called;
      std::sort(called.begin(), called.end());
      done.push_back({a, n, std::move(body), kind, {t.tails.begin(), t.tails.end()}, t.want_full, called, ind});
    } catch (const Reject& e) {
      std::string r = e.why;
      for (size_t i = 0; i + 8 <= r.size(); ++i)
        if (Hex8At(r, i, true)) r.replace(i, 8, "N");
      auto it = std::find_if(reasons.begin(), reasons.end(), [&](const auto& x) { return x.first == r; });
      if (it == reasons.end()) reasons.emplace_back(r, 1);
      else it->second += 1;
    }
  }
  if (opts.stats) {
    auto sorted = reasons;
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
    for (size_t i = 0; i < sorted.size() && i < 25; ++i) std::printf("%d %s\n", sorted[i].second, sorted[i].first.c_str());
  }

  // Check against the recompiled code: the same jump targets and the same calls.
  std::vector<Translation> kept;
  int dropped = 0;
  for (auto& d : done) {
    auto it = g.bodies.find(d.a);
    const std::string rb = StripComments(it == g.bodies.end() ? std::string_view() : std::string_view(it->second));
    std::set<uint32_t> theirs;
    const std::string_view kTail = "REX_MUSTTAIL return sub_";
    for (size_t at = rb.find(kTail); at != std::string::npos; at = rb.find(kTail, at + 1))
      if (auto v = Hex8At(rb, at + kTail.size(), true)) theirs.insert(*v);
    const bool their_tail_ind = rb.find("REX_TAIL_INDIRECT_FUNC") != std::string::npos;
    std::set<std::string> their_calls;
    for (size_t at = rb.find("(ctx, base)"); at != std::string::npos; at = rb.find("(ctx, base)", at + 1)) {
      size_t s = at;
      while (s > 0 && IsWord(rb[s - 1])) --s;
      const std::string tok = rb.substr(s, at - s);
      if (s >= 7 && rb.compare(s - 7, 7, "return ") == 0) continue;
      const bool sub = tok.size() == 12 && tok.starts_with("sub_") && Hex8At(tok, 4, true).has_value();
      const bool helper = tok.size() > 2 && tok.starts_with("__");
      if (sub || helper) their_calls.insert(tok);
    }
    if (rb.find("REX_CALL_INDIRECT_FUNC") != std::string::npos) their_calls.insert("indirect");
    std::set<uint32_t> our_tails(d.tails.begin(), d.tails.end());
    for (const auto& c : d.called)
      if (c.starts_with("sub_")) our_tails.erase(*ParseHex(c.substr(4)));
    bool our_tail_ind = false;
    for (const auto& l : d.body) {
      const size_t f = l.find_first_not_of(" \t");
      if (f != std::string::npos && l.compare(f, 16, "return Indirect(") == 0) our_tail_ind = true;
    }
    const std::set<std::string> ours_called(d.called.begin(), d.called.end());
    if (rb.empty() || theirs != our_tails || their_tail_ind != our_tail_ind || their_calls != ours_called) {
      ++dropped;
      continue;
    }
    kept.push_back(std::move(d));
  }
  done = std::move(kept);
  std::printf("%d dropped: their jumps differ from the recompiled code\n", dropped);

  // Every target is declared. One that is not hooked anywhere gets a wrapper the self-test can
  // replace with a stub (SF3_LEAF_STUB); generated functions are stubbed by their own hook.
  std::set<uint32_t> ours, tails, wrapped;
  for (const auto& d : done) {
    ours.insert(d.a);
    tails.insert(d.tails.begin(), d.tails.end());
  }
  for (uint32_t x : tails)
    if (!ours.count(x) && !taken.count(x)) wrapped.insert(x);
  std::string out =
      "// Generated by tools/leafgen from the game's code: never commit or ship it. The game's short\n"
      "// functions as C++.\n"
      "// SF3_LEAF_BEGIN(address, kind, full, testable): kind 1 touches only memory, 0 ends in a jump,\n"
      "// 2 calls other functions; full: sets every register it changes; testable: every function it\n"
      "// calls can be stubbed in the self-test.\n\n";
  for (uint32_t x : tails) out += std::string("SF3_LEAF_") + (wrapped.count(x) ? "STUB" : "TARGET") + "(" + Hex8(x) + ")\n";
  int memory_only = 0, jumps = 0, calls = 0;
  for (const auto& d : done) {
    auto nm = names.find(d.a);
    bool testable = true;
    for (uint32_t x : d.tails) testable = testable && (ours.count(x) || wrapped.count(x));
    out += "\nSF3_LEAF_BEGIN(" + Hex8(d.a) + ", " + std::to_string(d.kind) + ", " + (d.full ? "1" : "0") + ", " +
           (testable ? "1" : "0") + ")" + (nm != names.end() && !nm->second.empty() ? "  // " + nm->second : "") + "\n";
    for (size_t i = 0; i < d.body.size(); ++i) out += d.body[i] + (i + 1 < d.body.size() ? "\n" : "");
    out += "\nSF3_LEAF_END(" + Hex8(d.a) + ")\n";
    (d.kind == 1 ? memory_only : d.kind == 0 ? jumps : calls) += 1;
  }
  int left = 0;
  for (const auto& r : reasons) left += r.second;
  fs::create_directories(opts.out.parent_path(), ec);
  {
    std::ofstream f(opts.out, std::ios::binary);
    f.write(out.data(), std::streamsize(out.size()));
    if (!f) return "cannot write " + Text(opts.out);
  }
  std::printf("%zu functions (%d touch only memory, %d end in a jump, %d call others), %zu wrapped targets, %d left recompiled\n",
              done.size(), memory_only, jumps, calls, wrapped.size(), left);
  std::fflush(stdout);
  return {};
}

int Main(int argc, char** argv) {
  Options o;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
    if (a == "--root") o.root = fs::path(next());
    else if (a == "--pe") o.pe = fs::path(next());
    else if (a == "--out") o.out = fs::path(next());
    else if (a == "--max-size") o.max_size = std::stoi(next());
    else if (a == "--max-lines") o.max_lines = std::stoi(next());
    else if (a == "--plant") o.plant = true;
    else if (a == "--stats") o.stats = true;
    else {
      std::fprintf(stderr, "leafgen: unknown argument %s\n", a.c_str());
      return 2;
    }
  }
  if (o.root.empty() || o.pe.empty() || o.out.empty()) {
    std::fprintf(stderr, "usage: leafgen --root <dir> --pe <retail.pe> --out <sf3_leaf_gen.inc> [--max-size N] "
                         "[--max-lines N] [--plant] [--stats]\n");
    return 2;
  }
  const std::string err = Run(o);
  if (!err.empty()) {
    std::fprintf(stderr, "leafgen: %s\n", err.c_str());
    return 1;
  }
  return 0;
}

}  // namespace sf3::leafgen
