/* Pilot.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>

@interface Pilot : NSObject <NSCoding>
{
  id name;
  id address;
  id salary;
}

////////////////////////////////// User methods ////////////////////////////////

+ (id) pilotWithName:(id)theName address:(id)theAddress salary:(id)theSalary;

- (id)   address;
- (void) address:(id)theAddress;  
- (id)   name;
- (void) name:(id)theName;
- (id)   salary;
- (void) salary:(id)theSalary;


////////////////////////////////// Programmer methods ////////////////////////////////

- (void)dealloc;
- (NSString *)description;
- (void)encodeWithCoder:(NSCoder *)aCoder;
- (id)initWithCoder:(NSCoder *)aDecoder;
- (id) initWithName:(id)theName address:(id)theAddress salary:(id)theSalary;

@end
