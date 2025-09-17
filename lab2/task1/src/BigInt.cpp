#include "BigInt.hpp"
#include <iostream>

int main()
{
    BigInt a("3564728996789543236726789423542678943542");
    BigInt b("564372898972564836574867859433678953449335647892");
    BigInt expected("121932631571862410339465161399045027508533565115");

    std::cout << a * b << std::endl;
    std::cout << a.fft_multiply(b) << std::endl;
    std::cout << a.karatsuba_multiply(b) << std::endl;
   
    
    return 0;
}