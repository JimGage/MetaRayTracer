# C++ Meta Programming RayTracer

I originally wrote this in 2008 or 2009 before all of the constexpr support was available. 
I had been writing toy ray-tracers since 1995. After all of the novelty ray-tracers that I had
written over the years I wanted to see if it was possible to build a ray-tracer that ran in the 
compiler using C++.  

My approach was to use template meta-programming, which was in fashion at the time. since
getting the compiler to do floating point constants in templates wasn't supported in C++
when I started this endevour I decided to fake floating point values using integers and 
templates.  

Compilers and desktop computers at the time could barely handle the sheer awesomeness of 
this code. Coming in at a little under 700 lines of code, it would still take nearly half
an hour to compile, needed 2GiB of RAM, and would only generate a 20 x 15 pixel image.

![ray-traced output](images/result.png)

Releasing this under the "I Take No Responsiblity for This Code" license.

This code is released "as is" with little to no documentation and no warranty. I take no 
responsibilities for misspellings or damage that it may cause. Use the code as you see
fit to do whatever you want with it. The code is provided free of charge, but I won't
say no to tacos.
