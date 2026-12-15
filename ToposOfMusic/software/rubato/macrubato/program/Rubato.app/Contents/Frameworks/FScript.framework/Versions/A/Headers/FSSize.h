/* FSSize.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>

@class Number;

@interface FSSize : NSObject <NSCopying , NSCoding>
{
  NSSize rep;
}

// METHODS

+ (FSSize *)sizeWithNSSize:(NSSize)p;

- (id)copyWithZone:(NSZone *)zone;
- (NSString *)description;
- (void)encodeWithCoder:(NSCoder *)coder;
- (id)initWithCoder:(NSCoder *)coder;
- (FSSize *)initWithNSSize:(NSSize)p;
- (BOOL)isEqual:(id)anObject;
- (NSSize)NSSizeValue;


///////////////////////////////// USER METHODS /////////////////////////

+ (FSSize *)width:(float)w height:(float)h;

- (id)clone;
- (id)dup;
- (void)setValue:(id)operand2;
- (Number *)width;
- (Number *)height;
- (void)width: (float)w;
- (void)height:(float)h;

@end
