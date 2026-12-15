/*   FSBoolean.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import "FSNSObject.h"

@class True;
@class False;
@class Block;
@class Number;

@interface FSBoolean : NSObject <NSCopying,NSCoding>
{}

+ (False*) fsFalse;
+ (True*)  fsTrue;


- (id) autorelease;
- (id) copy;
- (id) copyWithZone:(NSZone *)zone;
- (unsigned) hash;
- (BOOL) isEqual:(id)object;
- (void) release;
- (id) retain;
- (unsigned int) retainCount;


////////////////////////////// USER METHODS FOR BOOLEAN //////////////////////

- (FSBoolean *)and:(Block *)operand;
- (FSBoolean *)clone;
- (FSBoolean *)dup;
- (id) ifFalse:(Block *)falseBlock;
- (id) ifFalse:(Block *)falseBlock ifTrue:(Block *)trueBlock;
- (id) ifTrue:(Block *)trueBlock;
- (id) ifTrue:(Block *)trueBlock ifFalse:(Block *)falseBlock;
- (FSBoolean *)not;
- (FSBoolean *)operator_ampersand:(FSBoolean *)operand2;
- (FSBoolean *) operator_bar:(FSBoolean *)operand2;
- (Number *) operator_plus:(id)operand2;
- (FSBoolean *)or:(Block *)operand;


@end

@interface True: FSBoolean
{}
@end

@interface False: FSBoolean
{}
@end
