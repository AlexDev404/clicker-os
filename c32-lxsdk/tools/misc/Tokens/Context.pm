package Tokens::Context;
use strict;

use vars qw ($VERSION @ISA);

$VERSION = '0.1';

sub import {
  $ENV{C32QUIET} or print STDERR "[Tokens::Tokens]";
}

# we just receive the name of the caller ...
sub new {
  my $class=shift;
  my $caller=shift;

  my $self = {};
  bless $self;

  # PATH is the complete path (as a list) within the CODE
  $self->{CALLER}=$caller;
  return $self;
}

sub setxhook {
  my $self=shift;
  my $keyword=shift;
  my $extra=shift;
  my $code=shift;

  exists $main::context->{hooks}->{$keyword} and 
    die "$self->{CALLER}: keyword $keyword already registered";
  $main::context->{hooks}->{$keyword}=[$extra, $code];

  return;
}

sub whendone {
  my $self=shift;
  my $code=shift;
  exists $main::context->{whendone} and
    die "block terminator function already set up";
  $main::context->{whendone}=$code;
  return;
}

sub sethook {
  my $self=shift;
  my $code=shift;
  my @keywords=@_;

  foreach my $keyword(@keywords) {
    exists $main::context->{hooks}->{$keyword} and 
      die "$self->{CALLER}: keyword $keyword already registered";
    $main::context->{hooks}->{$keyword}=["$self->{CALLER}.$keyword", $code];
  }
  return;
}
sub disable {
  my $self=shift;
  my @keywords=@_;

  foreach my $keyword(@keywords) {
    exists $main::context->{hooks}->{$keyword} and 
      die "$self->{CALLER}: keyword $keyword cannot be disabled (bound to @{$main::context->{hooks}->{$keyword}}";
    $main::context->{hooks}->{$keyword}=[];
  }
  return;
}

sub terminator {
  my $self=shift;
  my $code=shift;
  push @{$main::context->{terminators}},[$self->{CALLER}, $code];
}
# returns the content of the tagged item.
sub toString {
  my $self=shift;
  return $self->{CALLER};
}
# write stuffs to the 'body' section
sub write {
  my $self=shift;
  my $depth=shift;
  my $href=$main::context;
  my @values=@_;

  while ($depth) {
    exists $href->{upper} or
      die "excessive depth $depth in wrinit @_ on $main::context->{name}";
    $href=$href->{upper};
    $depth--;
  }
  push @{$href->{body}},@values;
}

# write stuffs to the 'init' section
sub wrinit {
  my $self=shift;
  my $depth=shift;
  my $href=$main::context;
  my @values=@_;

  while ($depth) {
    exists $href->{upper} or
      die "excessive depth $depth in wrinit @_ on $main::context->{name}";
    $href=$href->{upper};
    $depth--;
  }
  push @{$href->{init}},@values;
}
# write stuffs to the 'cleanup' section
sub wrfini {
  my $self=shift;
  my $depth=shift;
  my $href=$main::context;
  my @values=@_;

  while ($depth) {
    exists $href->{upper} or
      die "excessive depth $depth in wrfini @_ on $main::context->{name}";
    $href=$href->{upper};
    $depth--;
  }
  unshift @{$href->{cleanup}},@values;
}

# $ctx->depth() returns the context stack's depth
# $ctx->depth(<number>) returns a nested context from the stack.
sub depth {
  my $self=shift;
  my $href=$main::context;
  my $depth=shift;
  if (defined $depth) {
    while ($href && $depth>0) {
      exists $href->{upper} or die "requests a too deep context ($depth)";
      $href=$href->{upper};
      $depth--;
    }
    return $href;
  } else {
    $depth=0;
    while ($href) {
      exists $href->{upper} or last;
      $href=$href->{upper};
      $depth++;
    }
    return $depth;
  }
}

# copy a collection of context variables from parent context in this context
sub inherits {
  my $self=shift;
  my $ctx=$main::context;
  my @vars=@_;
  
  foreach (@vars) {
    my $parent=$ctx->{upper};
    while ($parent && !exists $parent->{$_}) {
      $parent=$parent->{upper};
    }
    $parent or die "cannot inherit $_ at $ctx->{name}";
    $ctx->{$_}=$parent->{$_};
  }
}


#return the context names from current downto toplevel
sub names {
  my $self=shift;
  my $ctx=$main::context;
  my @names=();
  while ($ctx) {
    if ($ctx->{naked}) {
      push @names,"<".$ctx->{naked}.">";
    } else {
      push @names,"'". $ctx->{name}."'";
    }
    $ctx=$ctx->{upper};
  }
  return "(".join(',',@names).")";
}
