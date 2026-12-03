# Code rules for AI agents

Follow these exactly. They describe the owner's hand-written style. Do not substitute
conventions from elsewhere, and do not "modernise" code to a different style.

## Braces

Allman. Every `{` goes on its own line. This includes `if`, `else`, `for`, `while`,
functions, classes and namespaces.

Always use braces, even for a single statement. Never put a body on the same line as the
condition.

```cpp
if (condition)
{
    do_thing();
}
else
{
    do_other_thing();
}
```

Not `if (condition) do_thing();` and not `if (condition) { do_thing(); }`.

## File layout

```
src/main.cpp                      the only file at the root
src/classes/                      headers, .hpp
src/class_implementations/         definitions, .cpp
```

- Headers are `.hpp`, never `.h`.
- One class per pair of files, named after the class in `PascalCase`:
  `Planet.hpp` / `Planet.cpp`, `CreatorMovement.hpp` / `CreatorMovement.cpp`.
- `main.cpp` includes `"classes/Planet.hpp"`. Files in `class_implementations/` include
  just `"Planet.hpp"`, because `src/classes` is on the include path.
- New `.cpp` files must be added to `add_executable` in `CMakeLists.txt` by hand. CMake
  does not pick them up on its own.

## Headers

- `#pragma once` at the top. No include guards.
- Includes: `<standard>` first, blank line, then `"project"` headers.
- Data members come first, under `private:` or `protected:`. Functions come after, under
  `public:`.
- Order inside `public:`: setters, then getters, then everything else, then the
  constructor and destructor **last**.
- Parameter lists stay on one line however long they get. Do not break parentheses open
  across lines.
- No function bodies in the header. Everything goes in the `.cpp`. The only exception is
  `= default`.
- No column alignment. One space around `=`, nothing padded to line up with the line
  above.
- No section-label comments such as `// Getters` or `// One line functions.`
- No doc-comment block above the class. Comments explain individual lines or members.

```cpp
#pragma once

#include <string>

#include "raylib.h"

class Planet
{
private:
    std::string name{ "Unnamed" };

    // Centre of the body, in world units.
    Vector3 position{ 0.0f, 0.0f, 0.0f };

public:
    void set_position(Vector3 new_position);

    const std::string & get_name() const;

    void draw() const;

    Planet() = default;
    Planet(std::string name, Vector3 position);
};
```

## Implementations

- Include only the matching `.hpp`. Rely on what that header already includes.
- `this->` on every member access, reads and writes alike.
- Assign in the constructor **body**. Do not use a member initialiser list, except to
  call a base class constructor (`: Sequence(data)`).
- Constructor parameters take the member's own name. Setter parameters take a `new_`
  prefix.
- `static` members are defined at the top of the `.cpp`.
- Globals are reached with `extern`.

```cpp
#include "Planet.hpp"

Planet::Planet(std::string name, Vector3 position)
{
    this->name = name;
    this->position = position;
}

void Planet::set_position(Vector3 new_position)
{
    this->position = new_position;
}
```

## Naming

- Classes: `PascalCase`, no underscores. `CreatorMovement`, never `Creator_Movement`.
- Functions: `snake_case`. `set_position`, `get_name`, `apply_to`, `draw`.
- Variables and members: `snake_case`.
- Write names out in full. No abbreviations, no `m_` prefix on members, no `k` prefix on
  constants. `horizontal_shrink_factor`, not `hsf`.

## const and constexpr

Default to `const`. Use `constexpr` only when the value is genuinely required in a
constant expression: an array bound, a template argument, a `static_assert`, or a read
inside a `constexpr` function.

`constexpr` on a literal that is only ever read at runtime adds nothing. A file-scope
`const` with a constant-expression initialiser is already computed at compile time.

## Inheritance

`AstralBody` is the base class for every celestial body; `Planet`, `Star` and `Asteroid`
derive from it.

- A function meant to be replaced by a derived class is `virtual` in the base.
- The derived version always carries `override`, never `virtual` again.
- A base class that is deleted through a base pointer needs
  `virtual ~Base() = default;`. This is the one destructor the rules below ask for, and
  it is not optional: without it the derived part of the object is never destroyed.
- Shared data in the base goes under `protected:`, not `private:`, so derived classes can
  reach it.
- A derived constructor calls the base constructor in its initialiser list
  (`: AstralBody(name, position, radius, surface_color)`) and assigns only its own members
  in the body. This is the one case where an initialiser list is correct.
- Bodies are handled as `AstralBody *` so the right override runs. Do not copy a body into
  a `std::vector<AstralBody>`: that slices off the derived part.

## Two rules that override the style above

These are semantics, not formatting. Keep them even though the reference code does not
have them.

1. **Keep `const` on member functions that do not mutate.** Without it a
   `const Planet &` cannot be drawn or queried.
2. **Do not declare empty destructors.** A user-declared destructor suppresses the
   implicit move constructor, so a `std::vector<Planet>` would start copying instead of
   moving. Only declare a destructor that does real work.

## General

- Prefer the simplest construct that does the job. The owner is learning C++ and reads
  every line; clever is worse than plain.
- Comments explain *why*, not *what*. Keep the owner's existing comments, including the
  informal ones, unless the code they describe is gone.
- Build with `cmake --build build` from the project root. Run with
  `build\Aperantosini.exe`.
