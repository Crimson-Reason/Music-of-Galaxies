/*   FSNSMutableString.h Copyright (c) 2000 Philippe Mougin.  */
/*   This software is open source. See the license.       */  

#import <Foundation/Foundation.h>

@class Number;

@interface NSMutableString (FSNSMutableString)

- (NSString *)clone;
- (NSString *)dup;
- (void)insert:(NSString *)str at:(Number *)index;
- (void)setValue:(id)operand2;

@end
