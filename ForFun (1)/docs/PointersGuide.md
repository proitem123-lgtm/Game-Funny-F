# Pointers Guide — how pointers are used in this codebase

This document explains pointer ownership, lifetime, and best practices for the project. It also includes concrete recommendations for refactoring raw pointers into safer smart-pointer patterns.

## Why pointers matter
C++ gives you control over ownership and lifetime. Using the right pointer type prevents memory leaks, use-after-free bugs, and confusing ownership relationships.

## Pointer types used in this codebase

- std::unique_ptr<T>
  - Single owner. Used for `Component`s stored in an `Entity`'s `components` vector. When the entity is destroyed, the components are automatically destroyed.

- std::shared_ptr<T>
  - Shared ownership. Used for champions on the bench/board so multiple systems can hold references without worrying who deletes them.

- std::weak_ptr<T>
  - Non-owning observer of a `shared_ptr`. Use `lock()` to obtain a `shared_ptr` if the object is still alive.

- T* (raw pointer)
  - Non-owning pointer used for transient relationships and for small performance-sensitive code paths. Must be validated before use.

## Common pitfalls in this project

- Dangling raw pointers:
  - `Creep::aggroTarget` is a raw pointer. The code avoids dangling pointers by validating `aggroTarget` at the start of each `UpdateCombat` tick. However, more robust approaches exist (see improvements).

- Cycles with `shared_ptr`:
  - Never form circular `shared_ptr` ownership (A holds shared_ptr<B>, B holds shared_ptr<A>). Use `weak_ptr` for the back-reference.

## Recommended patterns & refactors

1. Replace raw observer pointers with `weak_ptr` when both sides naturally use `shared_ptr`.

Example change for `Creep::aggroTarget`:

- Current (simplified):
```cpp
Entity* aggroTarget = nullptr;

void SetAggroTarget(Entity* t) { aggroTarget = t; }
```

- Suggested:
```cpp
std::weak_ptr<Entity> aggroTargetRef;

void SetAggroTarget(const std::shared_ptr<Entity>& t) { aggroTargetRef = t; }

void ClearAggroTarget() { aggroTargetRef.reset(); }

// usage
if (auto tgt = aggroTargetRef.lock()) {
    // safe to use tgt (std::shared_ptr<Entity>)
} else {
    // target expired
}
```

2. If you must use raw pointers as observers, centralize clearing logic so all raw references are invalidated when an object is removed (e.g., when moving a champion off the board). Right now, `Game::UpdateCombat` includes validation to avoid using freed objects.

3. Pass `shared_ptr<T>` by const reference for temporary uses: `void Foo(const std::shared_ptr<T>& p)`.

## When is an object freed?

- `unique_ptr`: Freed when the owning `unique_ptr` is destroyed or reset.
- `shared_ptr`: Freed when last `shared_ptr` reference is destroyed (reference count reaches 0).
- `weak_ptr`: never keeps the object alive. `weak_ptr::expired()` tells you if the object has been freed.

## Debugging tips

- To find who owns an object, search for `shared_ptr<YourType>` in the codebase.
- Insert debug prints in destructors (example in `examples/PointerExamples.cpp`) to see when objects are destroyed.
- Use address/pointer comparisons carefully; `shared_ptr.get()` gives the raw pointer for comparison but don't use that to decide ownership.

## Small checklist for changes
1. Pick pointer type according to ownership.
2. If using `weak_ptr`, always `lock()` before dereference.
3. If using raw pointers, ensure the lifetime is either guaranteed or validation runs before use.
4. Consider adding observer registries (subscribe/unsubscribe) instead of storing raw pointers across subsystems.

---

For hands-on learning, see `examples/PointerExamples.cpp` which demonstrates `unique_ptr`, `shared_ptr`, `weak_ptr`, and the raw pointer pitfall.
