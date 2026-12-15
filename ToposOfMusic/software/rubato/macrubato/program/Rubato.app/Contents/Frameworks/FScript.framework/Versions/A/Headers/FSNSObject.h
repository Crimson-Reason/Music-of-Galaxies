
/* FSNSObject.m Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */

#ifndef __FScript_FSNSObject_H__
#define __FScript_FSNSObject_H__

#import <Foundation/Foundation.h>

@class Array;
@class FSBoolean; 
@class Number;
@class NSString;
@class NSConnection;

@protocol FSNSObject

// USER METHODS 

- (id)classOrMetaclass;
- (Array *)enclose;
- (Array *)enclose:(Number *)operand2; 
- (id)operator_equal:(id)operand2;
- (id)operator_tilde_equal:(id)operand2;
- (FSBoolean *)operator_equal_equal:(id)operand2;
- (FSBoolean *)operator_tilde_tilde:(id)operand2; 
- (NSString *)printString;

@end

@interface NSObject(FSNSObject) <FSNSObject>

// OTHER METHODS

+ (id)classOrMetaclass;
+ replacementObjectForCoder:(NSCoder *)encoder;

- (id)classOrMetaclass;

// USER METHODS

- (Array *)enclose;
- (Array *)enclose:(Number *)operand2;
- (id)operator_equal:(id)operand2;
- (FSBoolean *)operator_equal_equal:(id)operand2;
- (id)operator_tilde_equal:(id)operand2;  
- (FSBoolean *)operator_tilde_tilde:(id)operand2;
- (NSString *)printString;
- (void)save; // may raise
- (void)save:(NSString *)operand2; // may raise
//- (id)value;
- (NSConnection *)vend:(NSString *)operand2;
//- (id)yourself;

@end

#endif /* __FScript_FSNSObject_H__ */
