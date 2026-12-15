/* FSNSDate.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>
 
@class FSBoolean;
@class Number;

@interface NSDate (FSNSDate)

////////////////////////// USER METHODS

+ (NSDate *) dateWithString:(NSString *)str;
+ (NSDate *) now;

- (id)clone;
- (id)dup;
- (id)max:(NSDate *)operand2;
- (id)min:(NSDate *)operand2;
- (FSBoolean *)operator_greater:(NSDate *)operand2;
- (FSBoolean *)operator_greater_equal:(NSDate *)operand2;
- (Number *) operator_hyphen:(NSDate *)operand2;
- (FSBoolean *)operator_less:(NSDate *)operand2;  
- (FSBoolean *)operator_less_equal:(NSDate *)operand2;

@end
