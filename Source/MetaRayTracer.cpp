// This code is released "as is" with little to no documentation and no warranty. I take no 
// responsibilities for misspellings or damage that it may cause. Use the code as you see
// fit to do whatever you want with it.The code is provided free of charge, but I won't
// say no to tacos.

#if defined(_MSC_VER)
#define  _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>

#pragma warning( disable: 4503 )

typedef unsigned int TMantissa;
#if defined(_MSC_VER)
typedef unsigned __int64 TMantissaResult;
#else
#include <stdint.h>
typedef unsigned int64_t TMantissaResult;
#endif
typedef int TExponent;

template <TMantissaResult bit, int count = 63, bool found = ( ( bit >> count ) & 1 ) >
struct msb_finder
{
   static int const value = msb_finder< bit, count - 1 >::value;
};

template < TMantissaResult bit, int count >
struct msb_finder< bit, count, true >
{
   static int const value = count;
};

template < TMantissaResult bit >
struct msb
{
   static int const value = msb_finder< bit >::value;
};

template< >
struct msb<0>
{
   static int const value = 0;
};

//-------------------
// shifter

template< TMantissaResult value, 
          int shiftamount, 
          bool positive = ( shiftamount > 0 ), 
          bool outofrange = ( shiftamount < -63 || shiftamount > 63   ) >
struct shift_right
{
   static TMantissaResult const value = value >> shiftamount;
};

template< TMantissaResult value, int shiftamount >
struct shift_right< value, shiftamount, false, false >
{
   static TMantissaResult const value = value << -shiftamount;
};

template< TMantissaResult value, int shiftamount, bool positive >
struct shift_right< value, shiftamount, positive, true >
{
   static TMantissaResult const value = 0;
};

//-------------------
// fp utils

template< TMantissaResult mantissa, TExponent exponent >
struct normalize
{
   static TMantissa const mantissa_value = 
      static_cast< TMantissa >( shift_right< mantissa,  msb< mantissa >::value - 31 >::value );
   static TExponent const exponent_value = exponent - ( 31 - msb< mantissa >::value );
};

template< TMantissaResult value_in, bool positive = ( value_in < ( 1LL << 63 ) ) >
struct int_abs
{
   static const TMantissaResult value = value_in;
};

template< TMantissaResult value_in >
struct int_abs<value_in, false >
{
   static const TMantissaResult value = (~value_in ) + 1;
};

//-------------------

template< int mantissa, TExponent exponent = 0, bool negative = ( mantissa < 0 ) >
struct TFloat
{
   typedef normalize< int_abs< mantissa >::value, exponent > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = negative;
};

//-------------------

typedef TFloat< 1, -1 > TValueOneHalf;
typedef TFloat< 0 > TValue0;
typedef TFloat< 1 > TValue1;
typedef TFloat< 2 > TValue2;
typedef TFloat< static_cast<int>(3.14159265356 * 65536.f ), -16 > TValuePi;
typedef TFloat< 180 > TValue180;

//-------------------

template< typename value >
struct negative
{
   typedef value intermediate_result;

   static const TMantissa mantissa_value = value::mantissa_value;
   static const TExponent exponent_value = value::exponent_value;
   static const bool negative_value = !value::negative_value;
};

//-------------------

// these helper templates could be broken up to make compiles a little bit faster
template< typename lhs, typename rhs, bool lhs_negative, bool rhs_negative, bool swap >
struct add_helper
{
   typedef normalize< static_cast< TMantissaResult >( lhs::mantissa_value ) + shift_right< rhs::mantissa_value, 
                      (lhs::exponent_value - rhs::exponent_value) >::value, lhs::exponent_value > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = lhs::negative_value;
};

template< typename lhs, typename rhs >
struct add_helper< lhs, rhs, false, true, false >
{
   typedef normalize< int_abs< static_cast< TMantissaResult >( lhs::mantissa_value ) - shift_right< rhs::mantissa_value, 
                     (lhs::exponent_value - rhs::exponent_value) >::value >::value, lhs::exponent_value > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = ( static_cast< TMantissaResult >( lhs::mantissa_value ) 
      - shift_right< rhs::mantissa_value, (lhs::exponent_value - rhs::exponent_value) >::value ) >= (1LL << 63);
};

template< typename lhs, typename rhs >
struct add_helper< lhs, rhs, true, false, false >
{
   typedef normalize< int_abs< shift_right< rhs::mantissa_value, (lhs::exponent_value - rhs::exponent_value) >::value 
      - static_cast< TMantissaResult >( lhs::mantissa_value ) >::value, lhs::exponent_value > intermediate_result;
   
   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = ( shift_right< rhs::mantissa_value, (lhs::exponent_value - rhs::exponent_value) >::value 
      - static_cast< TMantissaResult >( lhs::mantissa_value ) ) >= (1LL << 63);
};

template< typename lhs, typename rhs, bool lhs_negative, bool rhs_negative >
struct add_helper< lhs, rhs, lhs_negative, rhs_negative, true >
{
   typedef add_helper< rhs, lhs, rhs::negative_value, lhs::negative_value, false > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename lhs, typename rhs >
struct add
{
   static const TMantissa mantissa_value = add_helper< lhs, rhs, lhs::negative_value, rhs::negative_value, ( lhs::exponent_value < rhs::exponent_value) >::mantissa_value;
   static const TExponent exponent_value = add_helper< lhs, rhs, lhs::negative_value, rhs::negative_value, ( lhs::exponent_value < rhs::exponent_value) >::exponent_value;
   static const bool negative_value = add_helper< lhs, rhs, lhs::negative_value, rhs::negative_value, ( lhs::exponent_value < rhs::exponent_value) >::negative_value;
};

//-------------------

template< typename lhs, typename rhs>
struct sub
{
   typedef add< lhs, negative< rhs > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

//-------------------

template< typename lhs, typename rhs >
struct multiply
{
   typedef normalize< static_cast< TMantissaResult >( lhs::mantissa_value ) * static_cast< TMantissaResult >( rhs::mantissa_value ), 
      lhs::exponent_value + rhs::exponent_value > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = lhs::negative_value != rhs::negative_value;
};

//-------------------

template< typename lhs, typename rhs >
struct divide
{
   typedef normalize< (static_cast< TMantissaResult >( lhs::mantissa_value ) << 32 )
      / static_cast< TMantissaResult >( rhs::mantissa_value ), lhs::exponent_value - rhs::exponent_value - 32 > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = lhs::negative_value != rhs::negative_value;
};

//-------------------
template< typename square, typename approx_root, int iteration >
struct newton_raphson_sqrt
{
   typedef multiply< TValueOneHalf,
         add< newton_raphson_sqrt< square, approx_root, iteration - 1 >,
            divide< square, newton_raphson_sqrt< square, approx_root, iteration - 1 > >
         >
      > intermediate_result;
   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = false;
};

template< typename square, typename approx_root >
struct newton_raphson_sqrt< square, approx_root, 0 >
{
   static const TMantissa mantissa_value = approx_root::mantissa_value;
   static const TExponent exponent_value = approx_root::exponent_value;
   static const bool negative_value = false;
};

template< typename square >
struct square_root
{
   typedef newton_raphson_sqrt< square, square, 4 > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = false;
};

//-------------------

template< typename base, int exponent >
struct int_power
{
   typedef multiply< int_power< base, exponent - 1>,base > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename base >
struct int_power< base, 1 >
{
   static const TMantissa mantissa_value = base::mantissa_value;
   static const TExponent exponent_value = base::exponent_value;
   static const bool negative_value = base::negative_value;
};

template< int factorial_value >
struct int_factorial
{
   static const int value = int_factorial< factorial_value - 1 >::value * factorial_value;
};

template< >
struct int_factorial<1>
{
   static const int value = 1;
};

template< typename angle >
struct sin_radians
{
   typedef sub <  add < sub< angle,
         divide< int_power< angle, 3 >, TFloat< int_factorial< 3 >::value > > >,
         divide< int_power< angle, 5 >, TFloat< int_factorial< 5 >::value > > >,
         divide< int_power< angle, 7 >, TFloat< int_factorial< 7 >::value > > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename angle >
struct cos_radians
{
   typedef sub < add < sub< TValue1,
         divide< int_power< angle, 2 >, TFloat< int_factorial< 2 >::value > > >,
         divide< int_power< angle, 4 >, TFloat< int_factorial< 4 >::value > > >,
         divide< int_power< angle, 6 >, TFloat< int_factorial< 6 >::value > > > intermediate_result;
 
   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename angle >
struct tan_radians
{
   typedef divide< sin_radians< angle >, cos_radians< angle > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};


template< typename angle >
struct sin_degrees
{
   typedef sin_radians< divide< multiply< angle, TValuePi >, TValue180 > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename angle >
struct cos_degrees
{
   typedef cos_radians< divide< multiply< angle, TValuePi >, TValue180 > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

template< typename angle >
struct tan_degrees
{
   typedef divide< sin_degrees< angle >, cos_degrees< angle > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;
};

//-------------------
// vector 3

template< typename x_value, typename y_value, typename z_value >
struct vector3
{
   typedef x_value x;
   typedef y_value y;
   typedef z_value z;
};

template< typename lhs, typename rhs >
struct add_vector3
{
   typedef add< typename lhs::x, typename rhs::x > x;
   typedef add< typename lhs::y, typename rhs::y > y;
   typedef add< typename lhs::z, typename rhs::z > z;
};

template< typename lhs, typename rhs >
struct sub_vector3
{
   typedef sub< typename lhs::x, typename rhs::x > x;
   typedef sub< typename lhs::y, typename rhs::y > y;
   typedef sub< typename lhs::z, typename rhs::z > z;
};

// multiply_vector3< vector3, TFloat >
template < typename lhs, typename rhs >
struct multiply_vector3
{
   typedef multiply< typename lhs::x, typename rhs > x;
   typedef multiply< typename lhs::y, typename rhs > y;
   typedef multiply< typename lhs::z, typename rhs > z;
};

template< typename lhs, typename rhs >
struct element_multiply_vector3
{
   typedef multiply< typename lhs::x, typename rhs::x > x;
   typedef multiply< typename lhs::y, typename rhs::y > y;
   typedef multiply< typename lhs::z, typename rhs::z > z;
};

template< typename vector >
struct normalized_vector3
{
   typedef square_root< add< add< multiply< typename vector::x, typename vector::x >, 
      multiply< typename vector::y, typename vector::y > >, multiply< typename vector::z, typename vector::z > > > length;

   typedef divide< typename vector::x, length > x;
   typedef divide< typename vector::y, length > y;
   typedef divide< typename vector::z, length > z;
};

template< typename lhs, typename rhs >
struct dot_product
{
   typedef add< add< multiply< typename lhs::x, typename rhs::x >, multiply< typename lhs::y, typename rhs::y > >,
      multiply< typename lhs::z, typename rhs::z > > intermediate_result;

   static const TMantissa mantissa_value = intermediate_result::mantissa_value;
   static const TExponent exponent_value = intermediate_result::exponent_value;
   static const bool negative_value = intermediate_result::negative_value;

};

template < typename lhs, typename rhs >
struct cross_product
{
   typedef sub< multiply< typename lhs::y, typename rhs::z >, multiply< typename lhs::z, typename rhs::y > > x;
   typedef sub< multiply< typename lhs::z, typename rhs::x >, multiply< typename lhs::x, typename rhs::z > > y;
   typedef sub< multiply< typename lhs::x, typename rhs::y >, multiply< typename lhs::y, typename rhs::x > > z;
};

//-------------------
// ray

template< typename start, typename direction >
struct ray
{
   typedef start start_value;
   typedef direction direction_value;
};

// ----------------------------------------------------
// conversion

template< typename value >
struct value_converter
{
   static unsigned int const int_value = shift_right< value::mantissa_value, -(value::exponent_value+1) >::value;
};

// ----------------------------------------------------

template< bool condition, typename lhs, typename rhs >
struct conditional
{
   typedef lhs value;
};

template< typename lhs, typename rhs >
struct conditional< false, lhs, rhs >
{
   typedef rhs value;
};

// ----------------------------------------------------
// The objects

template< typename center, typename radius, typename color >
struct sphere_object
{
   typedef center center_value;
   typedef radius radius_value;
   typedef color color_value;
};

template< typename center, typename color >
struct point_light
{
   typedef center center_value;
   typedef color color_value;
};

typedef vector3< TValue1, TValue0, TValue0 > TColorRed;
typedef vector3< TValue0, TValue1, TValue0 > TColorGreen;
typedef vector3< TValue0, TValue0, TValue1 > TColorBlue;

typedef vector3< TValue0, TValue0, TValue1 > TDirectionUp;
typedef vector3< TValue0, TValue1, TValue0 > TDirectionForward;
typedef vector3< TValue1, TValue0, TValue0 > TDirectionRight;

typedef vector3< TValue0, TValue0, TValue0 > TVectorZero;

typedef TFloat< 1, 30 > TLargeValue;

// tracer values

typedef TVectorZero TCameraCenter;
typedef TDirectionForward TCameraDirection;
typedef TFloat< 25 > TFOV;
typedef multiply< tan_degrees< divide< TFOV, TValue2 > >, TValue2 > TFOVScale;


typedef point_light< vector3< TFloat< 30 >, TFloat< 0 >, TFloat< 30 > >,
                     vector3< TFloat< 1 >, TFloat< 1 >, TFloat< 1 > > > TLight1;

typedef sphere_object< vector3< TFloat< 0 >, TFloat< 60 >, TFloat< -8 > >,
                       TFloat< 7 >,
                       TColorRed > TSphere1;

typedef sphere_object< vector3< TFloat< 0 >, TFloat< 40 >, TFloat< 0 > >,
                       TFloat< 7 >,
                       TColorGreen > TSphere2;

typedef sphere_object< vector3< TFloat< 0 >, TFloat< 20 >, TFloat< 8 > >,
                       TFloat< 7 >,
                       TColorBlue > TSphere3;


//-------------------------------
// tracer

typedef TFloat< 2 > TValue2;
template< int x, int y, int width, int height, typename FOV >
struct camera
{
   typedef normalized_vector3< cross_product< TCameraDirection, TDirectionRight > > right;
   typedef cross_product< right, TCameraDirection > up;

   typedef divide< TFOVScale, TFloat< width > > fov_scale;

   typedef multiply< sub< TFloat< x >, divide< TFloat< width >, TValue2 > >, fov_scale > h_factor;
   typedef multiply< sub< TFloat< y >, divide< TFloat< height >, TValue2 > >, fov_scale > v_factor;

   typedef add_vector3< add_vector3< TCameraDirection, multiply_vector3< right, h_factor > >, multiply_vector3< up, v_factor > > direction;

   typedef ray< TCameraCenter, normalized_vector3< direction > > camera_ray;
};

template< typename time, typename normal, typename color >
struct trace_result
{
   typedef time time_value;
   typedef normal normal_value;
   typedef color color_value;
};


typedef trace_result< TLargeValue, TVectorZero, TVectorZero > TNoCollision;

template< typename incoming_ray, typename sphere, typename previous_result = TNoCollision >
struct trace_sphere
{
   typedef sub_vector3< typename incoming_ray::start_value, typename sphere::center_value > position_delta;
   typedef dot_product< position_delta, typename incoming_ray::direction_value > projected_distance;
   typedef dot_product< position_delta, position_delta > delta_squared;
   typedef sub< multiply< typename sphere::radius_value, typename sphere::radius_value >, sub< delta_squared, multiply< projected_distance, projected_distance > > > square;

   // TODO: track down why this subtract is backwards
   typedef typename conditional< square::negative_value, TLargeValue, sub< square_root< square >, projected_distance > >::value time;

   typedef add_vector3< typename incoming_ray::start_value, multiply_vector3< typename incoming_ray::direction_value, time > > intersection_point;
   typedef normalized_vector3< sub_vector3< intersection_point, typename sphere::center_value > > normal;

   typedef trace_result< time, normal, typename sphere::color_value  > collision_result;

   typedef typename conditional< time::negative_value, 
                       typename previous_result,
                       typename conditional< sub< time, typename previous_result::time_value >::negative_value, 
                                    collision_result, 
                                    typename previous_result >::value >::value result;


   static const TMantissa mantissa_value = time::mantissa_value;
   static const TExponent exponent_value = time::exponent_value;
   static const bool negative_value = time::negative_value;
};

template< typename incoming_ray, typename collision_info, typename light >
struct calculate_light
{
   typedef add_vector3< typename incoming_ray::start_value, multiply_vector3< typename incoming_ray::direction_value, typename collision_info::time_value > > intersection_point;

   typedef normalized_vector3< sub_vector3< typename light::center_value, intersection_point > > to_light;

   typedef dot_product< to_light, typename collision_info::normal_value > dot_value;

   typedef element_multiply_vector3< multiply_vector3< typename light::color_value, dot_value >, typename collision_info::color_value > light_value;
};

template< int x, int y, int width, int height >
struct trace_ray
{
   typedef typename camera< x, y, width, height, TFOV >::camera_ray camera_ray;

   typedef typename trace_sphere< camera_ray, TSphere1, 
           typename trace_sphere< camera_ray, TSphere2, 
           typename trace_sphere< camera_ray, TSphere3 >::result >::result >::result collision_result;

   typedef typename calculate_light< camera_ray, collision_result, TLight1 >::light_value lighting;

   typedef typename conditional< (collision_result::time_value::exponent_value >= -1),
      TVectorZero, lighting >::value color_value;

   typedef multiply< typename color_value::x, TFloat< 255 > > red;
   typedef multiply< typename color_value::y, TFloat< 255 > > green;
   typedef multiply< typename color_value::z, TFloat< 255 > > blue;
};


//--------------------------------------------
// recursive into buffer calls

template<int x, int y, int width, int height >
struct trace_row
{
   typedef trace_ray< x, y, width, height > ray_trace_result;
   
   static inline void trace_into( unsigned char * const buffer )
   {
      trace_row< x + 1, y, width, height >::trace_into( buffer + 3 );

      buffer[0] = static_cast<unsigned char>( value_converter< ray_trace_result::blue >::int_value );
      buffer[1] = static_cast<unsigned char>( value_converter< ray_trace_result::green >::int_value );
      buffer[2] = static_cast<unsigned char>( value_converter< ray_trace_result::red >::int_value );
   }
};

template<int y, int width, int height>
struct trace_row< width, y, width, height >
{
   static inline void trace_into( unsigned char * const Buffer )
   {
   }
};

template<int y, int width, int height >
struct trace_all
{
   static inline void trace_into( unsigned char * const buffer )
   {
      trace_row< 0, y, width, height >::trace_into( buffer );
      trace_all< y + 1, width, height >::trace_into( buffer + (width*3)  );
   }
};

template< int width, int height >
struct trace_all< height, width, height >
{
   static inline void trace_into( unsigned char * const buffer )
   {
   }
};

template< int width, int height >
struct trace_scene
{
   static inline void trace_into( unsigned char * const buffer )
   {
      trace_all< 0, width, height >::trace_into( buffer );
   }
};

namespace 
{
   int const kImageWidth = 20;
   int const kImageHeight = 15;
#pragma pack( push, 1 )
   struct 
   {
      unsigned char mIdentsize;
      unsigned char mColormaptype;
      unsigned char mImagetype;
      unsigned char mColormapSpecifier[5];
      short         mXOrigin;
      short         mYOrigin;
      short         mWidth;
      short         mHeight;
      unsigned char mPixelDepth;
      unsigned char mImageDescriptor;
   } kTargaHeader = { 0, 0, 2, { 0 }, 0, 0, kImageWidth, kImageHeight, 24, 1<< 5 };
#pragma pack( pop )
}

int main( int argc, char * argv[] )
{
   (argc);
   (argv);

   if ( FILE * fp = fopen( "out.tga", "wb" ) )
   {
      fwrite( &kTargaHeader, sizeof( kTargaHeader ), 1, fp );

      unsigned char buffer[ kImageWidth * kImageHeight * 3 ] = { 0 };

      trace_scene< kImageWidth, kImageHeight >::trace_into( buffer );

      fwrite( buffer, sizeof( buffer ), 1, fp );
   }

   return 0;
}