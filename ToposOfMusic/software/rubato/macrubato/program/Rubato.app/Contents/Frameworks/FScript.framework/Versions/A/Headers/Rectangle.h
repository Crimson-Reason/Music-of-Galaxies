/* Rectangle.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>

@class Number;
@class FSPoint;

@interface Rectangle : NSObject <NSCopying , NSCoding>
{
  NSRect rep;
}

// METHODS

+ (Rectangle *)rectangleWithNSRect:(NSRect)p;

- (id)copyWithZone:(NSZone *)zone;
- (NSString *)description;
- (void)encodeWithCoder:(NSCoder *)coder;
- (unsigned int)hash;
- (id)initWithCoder:(NSCoder *)coder;
- (Rectangle *)initWithNSRect:(NSRect)p;
- (BOOL)isEqual:(id)anObject;
- (NSRect)NSRectValue;


///////////////////////////////// USER METHODS /////////////////////////

- (id)clone;
- (FSPoint *)corner;
- (void)corner:(NSPoint)corner;
- (id)dup;
- (FSPoint *)extent;
- (void)extent:(NSPoint)extent;
- (void)setValue:(id)operand2;
- (FSPoint *)origin;

@end
