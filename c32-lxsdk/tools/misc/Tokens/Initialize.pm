package Tokens::Initialize;
use strict;
use vars qw ($VERSION @ISA);

# this package helps CodeMonkey plugins to insert code that should be called
# in initializer function. That function is for instance produced by mkexport.pl
# tool.
# Any item pushed into the initializers list using Tokens::Initialize::insert
# is inserted in the unit's init() function that will call it and fail if the
# initializer has failed.
# Note that no recovery action is taken by the init() function itself, so if
# you need it, make sure you have a CurrentAction available and use this.


$VERSION= '0.1';

my @initializers=();
my @declarations=();
return 1;

sub import {
  $ENV{C32QUIET} or print STDERR "[Tokens::Initialize]";
}

sub insert {
  my $init=shift;
  my $decl=shift;
  push @initializers,$init;
  push @declarations,$decl if defined $decl;
}

sub listall {
  my @inits=@initializers;
  @initializers=();
  return @inits;
}

sub listall_decls {
  my @inits=@declarations;
  @initializers=();
  return @inits;
}
