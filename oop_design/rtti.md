# RTTI (Run-Time Type Information)

RTTI is the language support for asking "what type is this object really?" at run time. It consists of two operators, `typeid` and `dynamic_cast`, and the `std::type_info` objects they rely on. `dynamic_cast` is covered in [casts.md](../type_semantics/casts.md); this note covers `typeid`, `type_info`, and the shared mechanism.

## std::type_info
`typeid(x)` returns a `const std::type_info&` (header `<typeinfo>`): a compiler-generated object, one per type, with static storage duration.

- `==` / `!=`: whether two `type_info`s denote the same type.
- `.name()`: implementation-defined string. Mangled on GCC/Clang (`i` for `int`, `3Foo` for `Foo`); demangle with `abi::__cxa_demangle` or `c++filt -t`.
- `.hash_code()`: equal for equal types; not guaranteed unique or stable across runs.
- `.before(other)`: an implementation-defined total order.
- Not copyable or assignable, so store a `const std::type_info*` (as in [std_any.cpp](../templates/std_any.cpp)).

To use a type as a map key, wrap it in `std::type_index` (`<typeindex>`), which is copyable, comparable, and hashable:

```cpp
std::unordered_map<std::type_index, Handler> handlers;
handlers[typeid(Foo)] = ...;
```

## Static vs Dynamic typeid
| Operand | Resolved | Result |
| --- | --- | --- |
| A type: `typeid(T)` | Compile time | `T` |
| Expression of non-polymorphic type | Compile time, expression not evaluated | Static type |
| Glvalue of polymorphic type | Run time, expression evaluated | Most-derived type |

```cpp
Base* p = new Derived;
typeid(p)  == typeid(Base*);   // the pointer itself is not polymorphic
typeid(*p) == typeid(Derived); // only if Base has a virtual function, else Base
```

- Top-level cv-qualifiers and references are ignored: `typeid(const int&) == typeid(int)`.
- `typeid(*p)` with null `p` of polymorphic type throws `std::bad_typeid`.

## Mechanism
The RTTI slot of the vtable (see [inheritance.md](inheritance.md)) holds a pointer to the class's `type_info`.

- Dynamic `typeid`: object → vtable pointer → RTTI slot → `type_info`. Two loads.
- `dynamic_cast`: same lookup, then a walk of the base-class graph. In the Itanium ABI (GCC/Clang) the `type_info` of a class is itself a derived type that records its bases: `__class_type_info` (no bases), `__si_class_type_info` (single), `__vmi_class_type_info` (multiple / virtual). This walk is why `dynamic_cast` costs more than `typeid`.
- `type_info` equality is a pointer compare when the objects are unique, but may fall back to comparing the name strings across shared-library boundaries.

## -fno-rtti
Disables `dynamic_cast` and `typeid` on polymorphic objects, and drops the `type_info` data from the binary. Virtual dispatch still works. Common in size- or latency-sensitive codebases.

Type erasure without RTTI: use the address of a per-type static or function as the type identity.

```cpp
template <class T>
inline constexpr char type_tag{};   // one distinct object per T

const void* id = &type_tag<T>;      // compare ids instead of type_infos
```

The per-type function-pointer table in [any.cpp](../stdlib/any.cpp) serves the same role: comparing table addresses identifies the stored type.
