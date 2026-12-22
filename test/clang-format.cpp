/* KeepEmptyLines */
// AtStartOfFile

#ifdef __linux__
	#pragma GCC diagnostic ignored "-Wunused-label"
	#pragma GCC diagnostic ignored "-Wunused-variable"
	#pragma GCC diagnostic ignored "-Wunused-parameter"
	#pragma GCC diagnostic ignored "-Wunused-value"
	#pragma GCC diagnostic ignored "-Wreturn-type"
	#pragma GCC diagnostic ignored "-Woverflow"
	#pragma GCC diagnostic ignored "-Wunused-function"
	#pragma GCC diagnostic ignored "-Wattributes"
	#pragma GCC diagnostic ignored "-Wunused-result"
	#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#endif

/* BasedOnStyle */

//
// Includes test
//

/* SortIncludes */
#include <concepts>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

//
// General test
//

/* Language */

/* Standard */
std::vector<std::set<int>> x;

/* DisableFormat */

/* ColumnLimit */

/* UseTab */

/* TabWidth */

//
// Preprocessor test
//

/* PPIndentWidth */
#ifdef __linux__
	#define FOO
#else
	#define BAR
#endif

//
// Using directives test
//

/* SortUsingDeclarations */
using std::function;
using std::iterator;
using std::set;
using std::shared_ptr;

//
// Indentation test
//

bool foo() {
	return false;
}

/* IndentExternBlock */
extern "C" {
	bool bar() {
		return false;
	}
}

/* IndentWidth */
class SomeClass {
public:
	SomeClass(const char*, const char*, const char*);

	/* ConstructorInitializerIndentWidth */
	SomeClass() :
		foo("test"),
		bar("test2"),
		baz("test3") {
	}

	std::string foo;
	std::string bar;
	std::string baz;
};

struct SomeStruct {
	std::string foo;
	std::string bar;
	std::string baz;
};

/* BracedInitializerIndentWidth */
class SomeClass c{
	"foo",
	"bar",
	"baz",
};

auto s = SomeStruct{
	.foo = "foo",
	.bar = "bar",
	.baz = "baz",
};

/* ContinuationIndentWidth */
int longFunction(int);

int i =           // VeryVeryVeryVeryVeryLongComment
	longFunction( // Again a long comment
		3'333);

/* IndentPPDirectives */
#if FOO2
	#if BAR
		#include <vector>
	#endif
#endif

/* NamespaceIndentation */
namespace out {
	int i;

	namespace in {
		int i;
	}
} // namespace out

/* IndentAccessModifiers */
class C {
	class D {
	public:
		void bar45() { };

	protected:
		D();
	};
};

/* IndentGotoLabels */
int fg() {
	if (false) {
label1:
		longFunction(2);
	}
label2:
	return 1;
}

/* IndentRequiresClause */
template<typename It>
requires std::is_pointer<It>::value
void sort(It begin, It end) {
	//....
}

/* RequiresExpressionIndentation */
template<typename T>
concept TemplateConcept = requires(T t) {
	std::is_abstract<T>::value;
};

/* IndentWrappedFunctionNames */
using VerySuperDuperJumboAsHellLongReturnTypeWhichExceedsSomeLengthLimit = void;

VerySuperDuperJumboAsHellLongReturnTypeWhichExceedsSomeLengthLimit
LoooooooooooooooooooooooooooooooongFunctionDeclaration();

/* IndentExportBlock */
// export {
// 	int test = 0;
// }

void TestIndentation() {
	/* IndentCaseBlocks */
	switch (4) {
		/* IndentCaseLabels */
		case 1: {
			static_cast<void>(0);
			break;
		}
		default: {
			static_cast<void>(0);
		}
	}

	/* LambdaBodyIndentation */
	using SomeReallyLongLambdaSignatureArgument = int;
	int someMethod(std::function<int(int)>);

	someMethod([](SomeReallyLongLambdaSignatureArgument foo) {
		return foo;
	});
}

//
// Alignment test
//

std::string TestAlignment() {
	/* AccessModifierOffset */
	struct test {
	public:
		int a;
		int b;
		std::string s;

	private:
	};

	/* AlignAfterOpenBracket */
	void someLongFunction(int argument1, int argument2, int argument3, int argument4,
		int argument5);

	/* AlignArrayOfStructures */
	struct test demo[] = { { 56, 23, "hello" }, { -1, 93'463, "world" },
		{ 7, 5, "!!" } };

	/* DerivePointerAlignment */

	/* PointerAlignment */
	int* a = new int;

	/* ReferenceAlignment */
	int& ref = *a;

	/* QualifierAlignment */
	const int i = 0;

	/* QualifierOrder */
	static const volatile int ii = 0;

	/* AlignEscapedNewlines */
#define A     \
	int aaaa; \
	int b;    \
	int dddddddddd;

	/* AlignOperands */
	long long aaa =
		11'111'111'111'111'111 +
		2'222'222'222'222'222 +
		33'333'333'333'333 +
		44'444'444'444'444;

	/* AlignTrailingComments */
	// Kind
	int aa;     // all these
	int ab;     // comments are

	int abcdef; // aligned

	// OverEmptyLines
	int a1;      // all these

	int ab1;     // comments are

	int abcdef1; // aligned

	/* AlignConsecutiveAssignments */
	// AcrossEmptyLines
	int ac = 1;

	int somelongname = 2;
	double c = 3;

	// AcrossComments
	int da = 3;
	/* A comment */
	double e = 4;

	// AlignCompound
	*a &= 2;
	int bbb = 2;

	// EnumAssignments
	enum class EnumAssignments {
		ONE         = 1,
		TWO_TWO     = 2,
		THREE_THREE = 3
	};

	// PadOperators
	*a >>= 2;
	bbb = 2;

	*a = 2;
	bbb >>= 2;

	/* AlignConsecutiveBitFields */
	class bit_fields {
		// AcrossEmptyLines
		int aaaa : 1;

		int b : 12;

		// AcrossComments
		int n1 : 8;
		/* A comment. */
		int n : 8;
	};

	/* AlignConsecutiveDeclarations */
	// AcrossEmptyLines
	unsigned int f11(void);
	void f12(void);

	size_t f13(void);

	// AcrossComments
	unsigned int f14(void);
	void f15(void);
	/* A comment */
	size_t f16(void);

	// AlignFunctionDeclarations
	unsigned int f17(void);
	void f18(void);
	size_t f19(void);

	// AlignFunctionPointers
	unsigned ix;
	int& r = bbb;
	int* p;
	int (*f)();

	/* AlignConsecutiveMacros */
	// AcrossEmptyLines
#define SHORT_NAME 42
#define LONGER_NAME 0x00'7F

#define EVEN_LONGER_NAME (2)

	// AcrossComments
#define foobar1(x) (x * x)
	/* Comment */
#define barbaz1(y, z) (y + z)

	/* AlignConsecutiveShortCaseStatements */
	int level = 0;
	switch (level) {
		case 0:
			foo();
			break;
		case 1:
			foo();
			break;
		default:
			foo();
			break;
	}

	// AcrossEmptyLines
	switch (level) {
		case 0:
			foo();
			break;

		case 1:
			foo();
			break;
		default:
			foo();
			break;
	}

	// AcrossComments
	switch (level) {
		case 0:
			foo();
			break;
			// Comment
		case 1:
			foo();
			break;
		default:
			foo();
			break;
	}

	// AlignCaseArrows
	// int test = switch (day) {
	// 	case THURSDAY, SATURDAY -> 8;
	// 	case WEDNESDAY          -> 9;
	// 	default                 -> 0;
	// };

	// AlignCaseColons
	switch (level) {
		case 0:
			foo();
			break;
		case 1:
			foo();
			break;
		default:
			foo();
			break;
	}
}

//
// Breaking test
//

void BreakDeclaration(int, int, int, int, int, int);

/* BreakAfterReturnType */
bool bar2() { };

int f() {
	return 1;
}

using ExtremelyLongTypeNameExtremelyLongTypeName = int;

ExtremelyLongTypeNameExtremelyLongTypeName AnotherLongName();

/* BreakFunctionDefinitionParameters */
void functionDefinition(int AAA, int BBB) {
}

/* AllowBreakBeforeNoexceptSpecifier */
void foobar(int arg1, double arg2) noexcept(
	noexcept(BreakDeclaration(1, 2, 3, 4, 5, 6)) &&
	noexcept(BreakDeclaration(1, 2, 3, 4, 5, 6)));

/* BreakInheritanceList */
class Base1 {
};

class Base2 {
};

class DerivedClass :
	Base1,
	Base2 {
};

struct SSS {
	/* BreakConstructorInitializers */
	SSS() :
		x(initializer1()),
		y(initializer2()) {
	}

	int x, y;

	int initializer1() { };
	int initializer2() { };
};

auto TestBreakAdjacentStringLiterals() {
	/* BreakAdjacentStringLiterals */
	return "Code"
		   "\0\52\26\55\55\0"
		   "x013"
		   "\02\xBA";
}

/* BreakTemplateDeclarations */
template<typename T>
T foo_template() {
}

template<typename T>
T foo_template(int aaaaaaaaaaaaaaaaaaaaa, int bbbbbbbbbbbbbbbbbbbbb) {
}

/* BreakBeforeConceptDeclarations */
template<typename T>
concept AbstractConcept = std::is_abstract<T>::value;

/* RequiresClausePosition */
template<typename It>
requires std::is_pointer<It>::value
void sort2(It begin, It end) {
	//....
}

/* BreakAfterOpenBracketBracedList */
std::vector<int> vec{ 1, 2, 3 };

/* BreakAfterOpenBracketFunction */
int foo(int, int);

/* BreakBeforeReturnType */
inline static void fsd();

/* BreakBeforeTemplateCloser */
class Foo {
};

class Bar {
};

template<typename Foo, typename Bar>
void templ1();

template<typename Foo, typename Bar>
void templ2();
template<typename Foo, typename Bar>
void templ3();

/* BreakFunctionDeclarationParameters */
void functionDeclaration(int a, int b);

// Declaration for TestBreaking()
int someVerySuperDuperJumboAsHellLongFunction() {
	return 0;
}

void TestBreaking() {
	/* BreakAfterAttributes */
	[[maybe_unused]] int i = 44;
	[[gnu::const]] [[maybe_unused]] int j;

	[[likely]] if (true)
		f();
	else
		f();

	switch (i) {
		[[unlikely]] case 1:
			++i;
			break;
		[[likely]] default:
			return;
	}

	/* BreakBeforeBinaryOperators */
	int aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa = 0;
	int aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa = 0;
	int aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa = 0;
	int ccccccccccccccccccccccccccccccccccccccccc = 0;
	using VerySuperDuperJumboAsHellLongReturnType = int;

	VerySuperDuperJumboAsHellLongReturnType VerySuperDuperJumboAsHellVariable =
		someVerySuperDuperJumboAsHellLongFunction();

	bool value =
		aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa +
		aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa ==
		aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa &&
		aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa >
		ccccccccccccccccccccccccccccccccccccccccc;

	/* BreakBeforeTernaryOperators */
	bool veryVeryVeryVeryVeryVeryVeryVeryVeryVeryVeryLongDescription = false;
	veryVeryVeryVeryVeryVeryVeryVeryVeryVeryVeryLongDescription ?
		"firstValue" :
		"SecondValueVeryVeryVeryVeryLong";

	/* BreakBeforeInlineASMColon */
	int result;

	asm("cmove %1, %[result]"
		: [result] "=r"(result)
		: "r"(3), "r"(new int) );

	/* BreakStringLiterals */
	const char* x =
		"veryVeryVeryVeryVeryVe"
		"ryVeryVeryVeryVeryVery"
		"VeryLongString";

	/* AlwaysBreakBeforeMultilineStrings */
	auto aaaa =
		"bbbb"
		"bbbb"
		"cccc";

	int aaa = 0;
	int bbbb = 1;
	int ccccc = 2;
	int ddddd = 3;
	int eeeeeeeeeeeeeeee = 4;

	/* BreakBinaryOperations */
	int bin = aaa + bbbb * ccccc - ddddd + eeeeeeeeeeeeeeee;

	bool a = false, b = false;

	/* BreakAfterOpenBracketIf */
	/* BreakBeforeCloseBracketIf */
	if constexpr (false || false) {
	}

	/* BreakAfterOpenBracketLoop */
	/* BreakBeforeCloseBracketLoop */
	while (a && b) { }

	/* BreakAfterOpenBracketSwitch */
	/* BreakBeforeCloseBracketSwitch */
	switch (a + b) { }

	/* BreakBeforeCloseBracketBracedList */
	std::vector<int>{ 1, 2, 3 };

	/* BreakBeforeCloseBracketFunction */
	foo(1, 2);
}

//
// Packing test
//

void pack1(int);
void pack3(int, int, int) { };
void pack4(int, int, int, int) { };

struct PackTest {
	/* PackConstructorInitializers */
	PackTest() :
		x(1),
		y(2) {
	}

	int x, y;
};

/* BinPackLongBracedList */
std::vector<int> xxx{ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
	19, 20, 21 };

/* PackParameters */

// BinPack
void f(int a, int bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb,
	int ccccccccccccccccccccccccccccccccccccccccccc);

// BreakAfter
void baz(int a, int b, int c, int d);

void TestWrapping() {
	/* PackArguments */

	// BinPack
	pack1(11'111'111'111);
	pack3(1'111'111, 2'222'222, 33'333'333'333);

	// BreakAfter
	pack4(1, 2, 3, 4);
}

//
// Wrapping
//

void WrapFunction(int, int, int, int, int, int);

void TestWarpping() {
	/* AllowAllArgumentsOnNextLine */
	WrapFunction(1'111'111'111, 22'222'222'222, 33'333'333'333, 44'444'444'444'444,
		5'555'555'555'555'555, 666'666'666'666'666);

	/* AllowAllParametersOfDeclarationOnNextLine */
	void myFunction(int aaaaaaaaaa, int bbbbbbbbbbbb, int cccccccccc,
		int dddddddddddddd, int eeeeeeeeeeeeeeee);
}

//
// Brace Wrapping test
//

/* BreakBeforeBraces */

/* BraceWrapping */

// AfterClass
class foobarclass {
public:
	int x;
};

// AfterFunction
void foo3() {
	bar2();
	bar2();
}

// AfterNamespace
namespace AfterNamespace {
	int foo2();
	int bar2();
} // namespace AfterNamespace

// AfterRequiresExpression
template<typename T>
concept TestAfterRequire = requires(T t) {
	foo(t);
};

// AfterStruct
struct foobar_struct {
public:
	int x;
};

// AfterUnion
union foo_union {
	int x;
};

// AfterExportBlock
// export {
// 	foo22();
// }

// AfterExternBlock
extern "C" {
	int extern_foo();
}

// SplitEmptyFunction
int f2() {
}

// SplitEmptyRecord
class SplitEmptyRecord { };

// SplitEmptyNamespace
namespace SplitEmptyNamespace { }

void TestBraceWrapping() {
	// IndentBraces (affects multiple test cases in this section)
	// AfterCaseLabel
	switch (foo()) {
		case 1: {
			bar2();
			break;
		}
		default: {
			bar2();
		}
	}

	// AfterControlStatement
	if (bar2()) {
	} else {
	}

	for (int i = 0; i < 10; ++i) {
	}

	// AfterEnum
	enum {
		elem1
	};

	// BeforeCatch
	try {
		foo();
	} catch (...) {
	}

	// BeforeElse
	if (false) {
	} else {
	}

	// BeforeLambdaBody
	void connect(std::function<int()>);

	connect([]() {
		return foo();
	});

	// BeforeWhile
	do {
		foo();
	} while (1);
}

//
// Spacing test
//

/* SpaceBeforeParens */

/* SpaceBeforeParensOptions */

// AfterFunctionDeclarationName
void f33();

// AfterFunctionDefinitionName
void f22() {
}

// AfterNot
// return not(a || b);

// AfterRequiresInClause
template<typename T>
requires(std::is_pointer<T>::value)
void fff() {
}

// AfterRequiresInExpression
template<typename T>
concept TestRequires = requires(T t) {
	std::is_abstract<T>::value;
};

// BeforeNonEmptyParentheses
void file_function(int a);
void file2();

void TestSpaceBeforeParensOptions() {
	// AfterControlStatements
	if (false) {
	}

	class overload {
		// AfterOverloadedOperator
		void operator++(int a);
	};

	// AfterPlacementOperator
	int* buff = 0;
	new (buff) int;
	delete buff;
}

/* SpacesInParens */

#ifndef __decltype__
	#define __decltype__
#endif

/* SpacesInParensOptions */

// InEmptyParentheses
void f444() {
	int x[] = { foo(), bar2() };
	if (true) {
		f();
	}
}

void TestSpacesInParensOptions() {
	int a = 0, b = 1;

	// ExceptDoubleParentheses
	__attribute__((noreturn));
	__decltype__((x));

	if ((a = b)) { }

	// InConditionalStatements
	if (false) {
		///...
	}

	// InCStyleCasts
	double y = 0.0;
	auto x = (int) y;

	// Other
	struct TestOther {
		TestOther f(TestOther&) & = delete;
	};
}

// SpacesInSquareBrackets
std::unique_ptr<int[]> foo22() {
	int ac[5];
}

/* SpaceAfterTemplateKeyword */
template<int>
void foo_template();

void TestSpacing() {
	/* SpaceBeforeAssignmentOperators */
	int xa = 5;
	xa += 42;

	/* SpaceAfterLogicalNot */
	!foo();

	/* SpaceAroundPointerQualifiers */
	void* const* xc = NULL;

	/* SpaceBeforeCpp11BracedList */
	int* arr = new int[3]{ 1, 2, 3 };

	struct Bar {
		int x;
	};

	Bar foo{ 3 };
	std::vector<int> values{ 1, 2, 3 };

	/* SpaceBeforeCaseColon */
	switch (1) {
		case 1:
			break;
		default:
			return;
	}

	/* SpaceAfterCStyleCast */
	(int) i;

	/* BitFieldColonSpacing */
	struct test {
		unsigned bf : 2;
	};

	/* SpaceBeforeInheritanceColon */
	class Base {
	};

	class Foo : Base {
	public:
		/* SpaceBeforeCtorInitializerColon */
		Foo(int y) :
			x(y) {
		}

		int x;
	};

	/* SpacesInLineCommentPrefix */
	// (add some spaces here to test)

	class TestOperator {
		/* SpaceAfterOperatorKeyword */
		bool operator==(int a);
	};

	/* SpaceBeforeEnumUnderlyingTypeColon */
	enum E : int {
	};

	/* SpaceBeforeRangeBasedForLoopColon */
	for (auto v : values) {
	}

	/* SpaceBeforeSquareBrackets */
	int ad[5][5];

	/* SpaceInEmptyBraces */
	class Unit {
	};

	auto a = [] { };
	int x{ };

	/* SpacesBeforeTrailingComments */
	if (true) { // foo1
		f();    // bar
	} // foo

	/* SpacesInAngles */
	static_cast<int>(44.99);

	/* SpacesInBlockComments */
	/*comment*/
}

//
// Short statements test
//

/* ShortNamespaceLines */
namespace a {
	int foo;
}

/* AllowShortFunctionsOnASingleLine */
void short_f() { }

int ShortFunction() {
	return 0;
}

class FooClass {
	void f() {
		short_f();
	}
};

void fs() {
	short_f();
}

void fd() {
}

/* AllowShortCompoundRequirementOnASingleLine */
template<typename T>
concept TestConcept = requires(T x) {
	{ x + 1 } -> std::same_as<int>;
};

/* AllowShortNamespacesOnASingleLine */
namespace a {
	class b;
}

/* AllowShortRecordOnASingleLine */
struct foobar {
};

struct barbaz {
	int i;
};

void TestShortStatements() {
	/* AllowShortLambdasOnASingleLine */
	auto lambda = [](int a) { };
	auto lambda2 = [](int a) {
		return a;
	};

	/* AllowShortBlocksOnASingleLine */
	while (false) {
	}

	while (false) {
		continue;
	}

	/* AllowShortLoopsOnASingleLine */
	while (false)
		continue;

	/* AllowShortIfStatementsOnASingleLine */
	if (false)
		return;

	if (false)
		return;
	else
		static_cast<void>(0);

	if (false)
		return;
	else {
		static_cast<void>(0);
	}

	/* AllowShortEnumsOnASingleLine */
	enum {
		en1,
		en2
	} myEnum = en1;

	/* AllowShortCaseExpressionOnASingleLine */
	switch (myEnum) {
		case en1:
			1;
		default:
			0;
	};

	/* AllowShortCaseLabelsOnASingleLine */
	int x = 1;
	switch (x) {
		case 1:
			x = 1;
			break;
		case 2:
			return;
	}
}

//
// Empty lines test
//

/* MaxEmptyLinesToKeep */
int f5() {
	int i = 1;
	i = foo();

	return i;
}

/* EmptyLineBeforeAccessModifier */
struct foo33 {
private:
	int i;

protected:
	int j;
	/* comment */

public:
	void foo44() {
	}

private:

protected:
};

/* EmptyLineAfterAccessModifier */
struct foo {
	// IndentAccessModifiers

private:
	int i;

protected:
	int j;
	/* comment */

public:
	void foo2() {
	}

private:

protected:
};

/* SeparateDefinitionBlocks */
struct FooStruct {
	int a, b, c;
};

namespace Ns {
	class Bar {
	public:
		struct Foobar {
			int a;
			int b;
		};

	private:
		int t;

		int method1() {
			// ...
		}

		enum List {
			ITEM1,
			ITEM2
		};

		template<typename T>
		int method2(T x) {
			// ...
		}

		int i, j, k;

		int method3(int par) {
			// ...
		}
	};

	class C {
	};
} // namespace Ns

int test_cast(int a, int b) {
	/* RemoveEmptyLinesInUnwrappedLines */
	int c = a + b;
}

/* WrapNamespaceBodyWithEmptyLines */
namespace N1 {
	namespace N2 {
		int x = 0;
	}
} // namespace N1

void TestKeepEmptyLines() {
	/* KeepEmptyLines */
	// AtStartOfBlock
	// AtEndOfBlock
	if (false) {
		{
			bar2();
		}
	}
}

//
// Comments test
//

/* FixNamespaceComments */
namespace longNamespace {
	void foo44();
	void bar45();
} // namespace longNamespace

/* ReflowComments */
// veryVeryVeryVeryVeryVeryVeryVeryVeryVeryVeryLongComment with plenty of information
/* second veryVeryVeryVeryVeryVeryVeryVeryVeryVeryVeryLongComment with plenty of
 * information */

//
// Macros test
//

//
// Trimming test
//

//
// Templates test
//

//
// Compactness
//

/* CompactNamespaces */
namespace FooNamesapce {
	namespace BarNamespace { }
} // namespace FooNamesapce

void TestCompactness() {
	int value = 3;

	/* CompactCaseLabels */
	switch (value) {
		case 1:
			foo();
			break;
		case 2:
			bar2();
			break;
	}
}

//
// Literals
//

void TestLiterals() {
	/* IntegerLiteralSeparator */
	// Binary
	// BinaryMinDigitsInsert
	// BinaryMaxDigitsRemove
	auto b1 = 0b10'1101;
	auto b2 = 0b110'1101;

	// Decimal
	// DecimalMinDigitsInsert
	// DecimalMaxDigitsRemove
	auto d1 = 2'023;
	auto d2 = 10'000;

	// Hex
	// HexMinDigitsInsert
	// HexMaxDigitsRemove
	auto h1 = 0xA'BC'DE;
	auto h2 = 0xAB'CD'EF;

	/* NumericLiteralCase */
	// ExponentLetter
	float a = 6.02e23 + 1.0e10;

	// HexDigit
	a = 0xAB'CD'EF;

	// Prefix
	a = 0xF0 | 0b1;

	// Suffix
	a = 1ULL;
}

//
// Unsorted settings
//

void TestUnsortedOptions() {
	/* Cpp11BracedListStyle */
	std::vector<int> x{ 1, 2, 3, 4 };
	new int[3]{ 1, 2, 3 };

	/* InsertBraces */
	if (true)
		return;
	else if (false)
		return;
	else
		return;
}

/* KeepEmptyLines */
// AtEndOfFile
/* InsertNewlineAtEOF */
