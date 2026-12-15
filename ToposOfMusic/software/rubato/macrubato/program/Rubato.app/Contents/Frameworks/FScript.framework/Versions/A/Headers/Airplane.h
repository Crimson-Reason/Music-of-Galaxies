/* Airplane.h Copyright (c) 1998-2001 Philippe Mougin. */ 
/* This software is open source. See the license. */

#import <Foundation/Foundation.h>

@interface Airplane : NSObject <NSCoding>
{
  id ident;
  id model;
  id capacity;
  id location;
}

////////////////////////////////// User methods ////////////////////////////////

+ (id) airplaneWithIdent:(id)theIdent model:(id)theModel capacity:(id)theCapacity location:(id)theLocation;

- (id)   capacity;
- (void) capacity:(id)theCapacity;  
- (id)   ident;
- (void) ident:(id)theIdent;
- (id)   location;
- (void) location:(id)theLocation;
- (id)   model;
- (void) model:(id)theModel;


////////////////////////////////// Programmer methods ////////////////////////////////

- (void)dealloc;
- (NSString *)description;
- (void)encodeWithCoder:(NSCoder *)aCoder;
- (id)initWithCoder:(NSCoder *)aDecoder;
- (id) initWithIdent:(id)theIdent model:(id)theModel capacity:(id)theCapacity location:(id)theLocation;

@end
