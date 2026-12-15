/* FSNSString.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#ifndef __FScript_FSNSString_H__
#define __FScript_FSNSString_H__

#import <Foundation/Foundation.h>

@class Block;
@class Array;
@class FSBoolean;
@class Number;

@interface NSString (FSNSString)

- (Array *) asArray;
- (Array *) asArrayOfCharacters;
- (Block *) asBlock;
- (Block *) asBlockOnError:(Block *)errorBlock;
- (id) asClass;
- (NSDate *) asDate;
- (NSMutableString *) asMutableString;
- (id) asPointer;
- (NSString *)at:(Number *)operand2;
- (NSString *)clone;
- (id) connect;
- (id) connectOnHost:(NSString *)operand2;
- (NSString *)max:(NSString *)operand2;
- (NSString *)min:(NSString *)operand2;
- (NSString *)operator_plus_plus:(id)operand2;
- (FSBoolean *)operator_greater:(NSString *)operand2;
- (FSBoolean *)operator_greater_equal:(NSString *)operand2;
- (FSBoolean *)operator_less:(NSString *)operand2;
- (FSBoolean *)operator_less_equal:(NSString *)operand2;
- (NSString *)printString;
- (NSString *)reverse;
- (Number *)size;

@end

#endif /* __FScript_FSNSString_H__ */
