/*   Number.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import "FSNSObject.h"

@class Array;
@class NSString; 
@class FSPoint;
@class FSBoolean;
@class Block;
 
@interface Number:NSObject <NSCopying , NSCoding>
//@interface Number:NSNumber
{ 
  unsigned retainCount;
@public
  union u_NumberRep
  {
    Number *next;
    double value;
  } rep;    
}

//   USER METHODS

+ new;

- (Number *)abs;
- (Number *)acos; // obsolete
- (Number *)arcCos;
- (Number *)arcSin;
- (Number *)arcTan;
- (NSDate *)asDate;
- (Number *)asin; // obsolete 
- (Number *)atan; // obsolete
- (FSBoolean *)between:(Number *)inf and:(Number *)sup;
- (Number *)ceiling;
- (Number *)clone;
- (Number *)cos;
- (Number *)cosh;
- (Number *)dup;
- (Number *)exp;
- (Number *)floor;
- (Number *)fractionPart;
- (Number *)integerPart;
- (Array *)iota; 
- (Number *)ln;
- (Number *)log;
- (Number *)max:(Number *)operand2;
- (Number *)min:(Number *)operand2; 
- (Number *)mod:(Number *)operand2;
- (Number *)negated;
- (Number *)operator_asterisk:(Number *)operand2 ;
- (Number *)operator_asterisk_asterisk:(Number *)operand2;  // obsolete
- (Number *)operator_hyphen:(Number *)operand2;
- (FSPoint *)operator_less_greater:(Number *)operand2;
- (Number *)operator_plus:(id)operand2;
- (Number *)operator_slash:(Number *)operand2;
- (FSBoolean *)operator_greater:(Number *)operand2;
- (FSBoolean *)operator_greater_equal:(Number *)operand2;
- (FSBoolean *)operator_less:(id)operand2;  
- (FSBoolean *)operator_less_equal:(Number *)operand2;
- (Number *)raisedTo:(Number *)operand2;
- (Number *)rand;
- (Array *) rand:(Number *)operand2;
- (Number *)sin;
- (Number *)sinh;
- (Number *)sqrt;
- (Number *)tan;
- (Number *)tanh;
- (void)to:(Number *)stop do:(Block *)operation;
- (void)to:(Number *)stop by:(Number *)step do:(Block *)operation;
- (NSString *)unicharToString;

//    SYSTEM METHODS 

+ (void)initialize;
+ numberWithDouble:(double)val;

- copy;
- copyWithZone:(NSZone *)zone;
- (void) dealloc;
- (double) doubleValue;
- (void) encodeWithCoder:(NSCoder *)aCoder;
- (BOOL) hasFrac_bool;
- (unsigned int) hash;
- (id) initWithCoder:(NSCoder *)aDecoder;
- initWithDouble:(double)val; // designated initializer
- (BOOL) isEqual:anObject; 
- (void) release;
- (id) retain;
- (unsigned int) retainCount;

// NSValue Class cluster primitives methods. Now obsolete.
//- (void)getValue:(void *)buffer;
//- (const char *)objCType; 

@end
