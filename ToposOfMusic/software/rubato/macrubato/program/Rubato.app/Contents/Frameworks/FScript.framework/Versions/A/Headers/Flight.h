/* Flight.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>

@interface Flight : NSObject <NSCoding>
{
  id ident;
  id pilot;
  id airplane;
  id departureDate;
  id arrivalDate;
  id departureLocation;
  id arrivalLocation;
}

////////////////////////////////// User methods ////////////////////////////////

+ (id) flightWithIdent:(id)theIdent pilot:(id)thePilot airplane:(id)theAirplane departureDate:(id)theDepartureDate arrivalDate:(id)theArrivalDate departureLocation:(id)theDepartureLocation arrivalLocation:(id)theArrivalLocation;

- (id)   airplane;
- (void) airplane:(id)theAirplane;  
- (id)   arrivalDate;
- (void) arrivalDate:(id)theArrivalDate;
- (id)   arrivalLocation;
- (void) arrivalLocation:(id)theArrivalLocation;
- (id)   departureDate;
- (void) departureDate:(id)theDepartureDate;
- (id)   departureLocation;
- (void) departureLocation:(id)theDepartureLocation;
- (id)   ident;
- (void) ident:(id)theIdent;
- (id)   pilot;
- (void) pilot:(id)thePilot;


////////////////////////////////// Programmer methods ////////////////////////////////

- (void)dealloc;
- (NSString *)description;
- (void)encodeWithCoder:(NSCoder *)aCoder;
- (id)initWithCoder:(NSCoder *)aDecoder;
- (id) initWithIdent:(id)theIdent pilot:(id)thePilot airplane:(id)theAirplane departureDate:(id)theDepartureDate arrivalDate:(id)theArrivalDate departureLocation:(id)theDepartureLocation arrivalLocation:(id)theArrivalLocation;


@end
