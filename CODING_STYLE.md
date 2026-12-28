
# Coding style

Coding style used in this repository.

## Table of contents

- [Coding style](#coding-style)
  - [Table of contents](#table-of-contents)
  - [Comments](#comments)
  - [Descriptive naming](#descriptive-naming)
  - [Variable and function paramemter naming](#variable-and-function-paramemter-naming)
  - [Function and class naming](#function-and-class-naming)
  - [File naming](#file-naming)
  - [Class design](#class-design)
    - [class members](#class-members)
    - [static corretness](#static-corretness)
    - [class structure](#class-structure)
  - [Includes and forward declarations](#includes-and-forward-declarations)
  - [Line length](#line-length)
  - [File structure](#file-structure)
  - [Formatting](#formatting)
  - [Other](#other)

## Comments

Every file, class, enum, function, variable etc. should be documented.

See doxygen reference below for valid commands.\
Exception to reference we're using `@` instead of `\` to prefix commands.

- [Doxygen reference](https://www.doxygen.nl/manual/commands.html)

Add sufficient comments to function definitions that are long or complex.

Inline and single sentence comments do not require a dot.

[Table of Contents](#table-of-contents)

## Descriptive naming

Do not use abbreviations at all to name symbols (functions/variables/classes/enums ...).\
Try to name things as short as possible while maintaining they're descriptive.

[Table of Contents](#table-of-contents)

## Variable and function paramemter naming

snake_case

[Table of Contents](#table-of-contents)

## Function and class naming

CamelCase

[Table of Contents](#table-of-contents)

## File naming

- Single word filenames are lowecase e.g. `pipeline.cpp`
- Multiword filenames are CamelCase e.g. `VulkanContext.cpp`

[Table of Contents](#table-of-contents)

## Class design

### class members

_snake_case (with underscore)

### static corretness

If a class method does not access class members it should be declared `static`.

### class structure

For readability, navigation and consistency reasons, public members are declared first.

In order, constructor/destructor, followed by operators, followed by the rest of
class methods and finally class variables.

All class methods are defined outside the class header in cpp file and are ordered
same as in class.\
Inline methods can be defined in class or outside class but in header.

## Includes and forward declarations

Forward declare types that are used in private class section only\
Include headers for types in public class section.\
Always include system headers explicitly (except those which are already included in main header).

Rationale:

- Types in private section that don't exist in public section are never needed by other TU's.
- Types in public section are mostly needed by other TU's.
- Explicit include of system headers allows to opt out of precompiled header.

## Line length

Try to keep line lengths up to 87-120 columns.\
VSCode settings in repo provide rulers that help to maintain that.

[Table of Contents](#table-of-contents)

## File structure

Each class its own file.

Exception to this may be enums or helper classes/structs that complement the main class,\
enums that are included in multiple files should be defined in their own file.

[Table of Contents](#table-of-contents)

## Formatting

All formatting is handled by `clang-format` bundled with `C/C++` extension which uses
`.clang-format` file.

However due to settings it's not invoked automatically, press `CTRL+S` to invoke.

## Other

Don't try to save space, blank lines and extra comments are neither harm nor performance hit,
they aid in code readability and better understanding of what something does.

[Table of Contents](#table-of-contents)
