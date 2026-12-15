/* FSNSArray.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  
#import <Foundation/Foundation.h>

@class Block;
@class Array;
 
@interface NSArray(FSNSArray)

- (id)fsmap;
- (id)operator_backslash:(Block*)operand2;
- (Array *)operator_backslash_backslash:(Block*)operand2;
- (NSString *)printString;

@end
