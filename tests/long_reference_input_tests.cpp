#include "long_reference_input.hpp"
#include "test_check.hpp"

int main(){
    using namespace long_reference;
    Row a{},b{};
    JK_CHECK(parse("case_0,0,100,200,1,2,0,101,202,1,2,0,0,0,7\n",a));
    JK_CHECK(parse("case_0,1,101,202,1,2,0,102,204,1,2,0,0,0,8\r\n",b));
    JK_CHECK(continues(a,b));
    ++b.tick;JK_CHECK(!continues(a,b));--b.tick;
    ++b.before.x;JK_CHECK(!continues(a,b));
    JK_CHECK(!parse("case,0,1,2,3,4,0,1,2,3,4,0,0,0",b));
    JK_CHECK(!parse("case,0,1,2,3,4,0,1,2,3,4,0,0,0,1,2",b));
    JK_CHECK(!parse("case,0,2147483648,2,3,4,0,1,2,3,4,0,0,0,1",b));
    JK_CHECK(!parse("case,0,1,2,3,4,0,1,2,3,4,0,8,0,1",b));
    JK_CHECK(!parse("case,0,1,2,3,4,0,1,2,3,4,0,0,0,-1",b));
    JK_CHECK(!parse("bad/name,0,1,2,3,4,0,1,2,3,4,0,0,0,1",b));
    JK_CHECK(parse("case,0,-256,0,0,0,0,0,0,0,0,0,0,-512,0",b));
    JK_CHECK(b.before.x==-256&&b.wind==-512);
}
