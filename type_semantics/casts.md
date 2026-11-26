# Casts

| Cast | What it does | Checked | Runtime cost |
| --- | --- | --- | --- |
| `static_cast` | Conversion between related types | Compile time | None, or the conversion itself (e.g. int → float) |
| `dynamic_cast` | Downcast / crosscast in a polymorphic hierarchy | Run time | RTTI lookup |
| `const_cast` | Add or remove `const` / `volatile` | Compile time | None |
| `reinterpret_cast` | View a pointer / reference as an unrelated type, or pointer ↔ integer | Not checked | None |
| `std::bit_cast` | Copy the bits of a value into a new value of another type | Compile time (size, trivially copyable) | A copy, usually a single `mov` |

Rule of thumb: use the weakest cast that compiles. `static_cast` by default, `dynamic_cast` only when the type is truly unknown until run time, `bit_cast` for type punning, and `const_cast` / `reinterpret_cast` only at boundaries with legacy or raw-memory code.

## static_cast
Conversions the compiler can verify are *plausible* from the types alone:
- numeric conversions (`int` ↔ `double`, narrowing), `enum` ↔ integer;
- `void*` ↔ `T*`;
- up and down a class hierarchy;
- explicit constructors and conversion operators;
- to an rvalue reference, which is all `std::move` is (see [references.md](references.md)).

The downcast is the dangerous one: `static_cast<Derived*>(base)` does no check, so it is UB if the object is not actually a `Derived`. It is only safe when the type is known by construction, e.g. CRTP (see [design-patterns.md](../system_design/design-patterns.md)).

Unlike `reinterpret_cast`, it adjusts the pointer value when needed (multiple inheritance puts the second base at a nonzero offset).

## dynamic_cast
Run-time checked cast. The source type must be polymorphic (at least one virtual function), because the check reads the RTTI entry of the vtable (see [rtti.md](../oop_design/rtti.md)).

```cpp
if (auto* d = dynamic_cast<Derived*>(base)) { ... } // nullptr on failure
auto& d = dynamic_cast<Derived&>(*base);            // throws std::bad_cast on failure
```

- Also does crosscasts (sibling base to sibling base), which `static_cast` cannot.
- `dynamic_cast<void*>(p)` returns the address of the most-derived object.
- Cost is a walk of the base-class graph, so keep it out of hot paths. Needing it often usually means a missing virtual function or a `std::variant`.
- Unavailable under `-fno-rtti`.

## const_cast
The only cast that can change `const` / `volatile`. It never changes the type otherwise.

The cast itself is always fine; what matters is the object underneath:

```cpp
int a = 1;
const int b = 2;
const int* pa = &a;
const int* pb = &b;
*const_cast<int*>(pa) = 3; // OK: a was never const
*const_cast<int*>(pb) = 3; // UB: b was declared const
```

Legitimate uses:
- calling a const-incorrect legacy API that does not actually modify;
- implementing a non-const member function by forwarding to the const overload.

If the goal is to modify a member inside a const method, use `mutable` instead (see [const.md](const.md)).

## reinterpret_cast
Tells the compiler to treat a pointer or reference as a different type, or converts pointer ↔ integer. It generates no code and cannot remove `const`.

The cast compiles for almost anything. The UB comes from *using* the result in a way that breaks strict aliasing (below). What is actually safe:
- pointer → `uintptr_t` and back (see [pointers_allocators.md](../memory/pointers_allocators.md));
- any object pointer → `char*` / `unsigned char*` / `std::byte*` to inspect its bytes;
- round trip `T*` → `U*` → `T*`, using only the final `T*`;
- recovering a `T*` from storage where a `T` really lives, with `std::launder` when needed (see [pointers_allocators.md](../memory/pointers_allocators.md)).

## Strict Aliasing and Type Punning
Strict aliasing: an object may only be accessed through a glvalue of
- its own type (ignoring cv-qualifiers and signed/unsigned), or
- `char`, `unsigned char`, or `std::byte`.

The compiler relies on this: an `int*` and a `float*` are assumed never to point at the same memory, so a write through one need not reload the other. Breaking the rule gives miscompiles that only show up with optimization on.

```cpp
float f = 1.0f;
uint32_t bad = *reinterpret_cast<uint32_t*>(&f); // UB: reads a float through uint32_t

uint32_t ok;
std::memcpy(&ok, &f, sizeof ok);                 // OK, compiles to a single mov

auto best = std::bit_cast<uint32_t>(f);          // OK, C++20
```

Reading the inactive member of a `union` is also UB in C++ (it is allowed in C).

The same rule applies to decoding wire messages: `reinterpret_cast<const Msg*>(buf)` on a receive buffer is UB because no `Msg` object lives there, and the buffer may also be misaligned for `Msg`. It is widely done anyway with packed structs. The conforming forms are `memcpy` into a local `Msg`, or `std::start_lifetime_as<Msg>(buf)` (C++23, check standard-library support).

## std::bit_cast (C++20, `<bit>`)
`std::bit_cast<To>(from)` returns a new `To` whose bytes equal those of `from`.

- Requires `sizeof(To) == sizeof(From)` and both trivially copyable; otherwise it fails to compile.
- It is `memcpy` with a return value, and unlike `memcpy` it is `constexpr`.
- It converts *values*, not views. `bit_cast<U*>(t_ptr)` just produces a differently typed pointer and gives no aliasing protection.

## C-style and Functional Casts
`(T)x` and `T(x)` try, in order: `const_cast`, `static_cast`, `static_cast` + `const_cast`, `reinterpret_cast`, `reinterpret_cast` + `const_cast`. The first one that compiles wins.

So the same syntax can silently turn into a `reinterpret_cast` or drop `const` after an unrelated refactor. Avoid it; the named casts state the intent and are greppable.
