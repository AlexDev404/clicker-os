namespace ksyms {
	namespace kds {
		int lookup(char*);
	}
}

namespace koLib {
	namespace set {
		namespace avl {
			void* CTOR(void*);
			void DTOR(void*);
			void add(void*);
			void* find(void*);
		}
	}
}

namespace a {
namespace b {
namespace c {
namespace d {
namespace e {
namespace f {
namespace g {
namespace h {
namespace i {
namespace j {
namespace k {
namespace l {
  void print(char*);
}}}}}}}}}}}}

namespace ksyms {
	namespace thisIsAVeryLongIdentifier {
		void helloWorld();
	}
	extern char* name;
}


main()
{
   a::b::c::d::e::f::g::h::i::j::k::l::print("hello");
   ksyms::thisIsAVeryLongIdentifier::helloWorld();
   koLib::set::avl::CTOR((void*)0);
}

