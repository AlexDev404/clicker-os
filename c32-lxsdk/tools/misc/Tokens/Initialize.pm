package Tokens::Initialize;
use strict;
use vars qw ($VERSION @ISA);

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
