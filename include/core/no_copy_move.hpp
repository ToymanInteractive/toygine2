//
// Copyright (c) 2026 Toyman Interactive
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this
// software and associated documentation files (the "Software"), to deal in the Software
// without restriction, including without limitation the rights to use, copy, modify, merge,
// publish, distribute, sublicense, and / or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions :
//
// The above copyright notice and this permission notice shall be included in all copies or
// substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
// PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
// FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.
//
/*!
  \file   no_copy_move.hpp
  \brief  Macro that deletes the copy and move special members of a class.

  Defines TOYGINE_NO_COPY_MOVE, which a class invokes in its public section to delete copy and move construction and
  assignment in one statement. Used where an instance must stay at a fixed address its callers reference, such as the
  log sink interface.

  \note Included by core.hpp only; do not include this file directly.
*/

#ifndef INCLUDE_CORE_NO_COPY_MOVE_HPP_
#define INCLUDE_CORE_NO_COPY_MOVE_HPP_

/*!
  \def TOYGINE_NO_COPY_MOVE(ClassName)

  \brief Deletes all four copy and move special member functions of \a ClassName.

  Expands to deleted declarations of the copy constructor, copy assignment operator, move constructor, and move
  assignment operator. A class derived from a non-copyable, non-movable base loses these members implicitly, and MSVC
  reports that as C4625, C4626, C5026, and C5027; declaring the deletions explicitly silences them. The four warnings
  are off by default and \c /Wall enables them.

  Place it in the \c public section after the destructor declaration.

  \param ClassName Unqualified name of the enclosing class.

  \note Declares no destructor; the class declares it separately.
*/
#define TOYGINE_NO_COPY_MOVE(ClassName)                                                                                \
  ClassName(const ClassName &)             = delete;                                                                   \
  ClassName & operator=(const ClassName &) = delete;                                                                   \
  ClassName(ClassName &&)                  = delete;                                                                   \
  ClassName & operator=(ClassName &&)      = delete

#endif // INCLUDE_CORE_NO_COPY_MOVE_HPP_
