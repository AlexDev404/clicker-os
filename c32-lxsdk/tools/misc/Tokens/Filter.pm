package Tokens::Filter;
use strict;

use vars qw ($VERSION @ISA);

#@ISA= ();

$VERSION = '0.1';

sub import {
  $ENV{C32QUIET} or print STDERR "[Tokens::Filter]";
}

#sub DESTROY {
#  print STDERR "Tokens::Filter destroyed\n";
#}

# we expect arguments to be $path, $runningref
sub new {
  my $class=shift;
  my @path=split /:/,shift;
  my $coderef=shift;
  
  my $self = {};
  bless $self;
  
  # PATH is the complete path (as a list) within the CODE
  $self->{PATH}=\@path;
  # CODE points towards the whole @running stack
  $self->{CODE}=$coderef;
  
  foreach (0 ... $#path-1) {
    $$coderef[$path[$_]]->{type} eq 'LIST' or do {
      &main::dump_code($coderef);
      die "unexpected type '$$coderef[$path[$_]]->{type}' for '$$coderef[$path[$_]]->{content}'($_) decoding ".
	join ":",@path;
    };
    $coderef = $$coderef[$path[$_]]->{content};
  }

  # HERE is the deepest LIST on the @running stack (according to PATH)
  $self->{HERE}=$coderef;

  $self->{THIS}=$path[-1];

  return $self;
}

sub subset {
  my $ref=shift;
  my $subitem=shift;
  my $new={};
  my $path=$ref->{PATH};
  my $coderef=$ref->{HERE};
  $subitem+=$ref->{THIS};
  %{$new}=%{$ref};

  $$coderef[$subitem]->{type} eq 'LIST'
    or die "sub-set $subitem of ".$ref->show." is not a list";
  push @{$path},$subitem;
  $new->{HERE}=$$coderef[$subitem]->{content};
  $new->{THIS}=0;
  bless $new;
  return $new;
}

sub isempty {
    my $self=shift;
    return $#{$self->{HERE}}==-1;
}


sub show {
  my $self=shift;
  my $name="path @{$self->{PATH}} leads to ($self->{THIS}) [";

  foreach (@{$self->{HERE}}) {
    if ($_->{type} eq 'LIST') {
      $name.="LIST:[".&main::makeflat($_->{content})."] ";
    } else {
      $name.=($_->{content})?"$_->{type}:$_->{content} ":"$_->{type} ";
    }
  }
  $name.="]";

  $name.="\n mismatch: $self->{mismatch}" if $self->{mismatch};
  return $name;
}

# returns the content of the tagged item.
sub toString {
  my $self=shift;
  return $self->{HERE}->[$self->{THIS}]->{content};
}

# requires decoding to apply at N upper level
sub up {
  die "not yet implemented";
}

# apply a matching filter on HERE.
# usage: filter (pre-match, <list-of-tags>)
#  each token's content will be saved for further retrieval with ->content.
#  each 'tag' has the form <tagname|THIS>[:]
#  returns a list of identified content ...
sub match {
  my $self=shift;
  my $this=shift;
  my @pat=@_;
  my @content=();

#  print STDERR "pattern is $#pat long, data is $#{$self->{HERE}}\n";
#  print STDERR "pattern offset is $this, data offset is $self->{THIS}\n";

  #you're requesting a pattern that is longer than the current expression
  $self->{mismatch}="pattern (@pat) too long";
  return 0 if ($self->{THIS} < $this) ||
    ($#pat - $this > $#{$self->{HERE}} - $self->{THIS});

  # where in the sequence do we start checking ?
  my $start = $self->{THIS} - $this;

  foreach (0 ... $#pat) {
    my ($type,$val,$re)=split /:/,$pat[$_];

    if (defined $re and !$re) {
      $val=':'; $re=undef;
    }

    do {
      $self->{TYPE}=$self->{HERE}->[$start+$_]->{type};
      $self->{"_$_"}=$self->{HERE}->[$start+$_];
      next;
    } if $_ == $this;

    $self->{mismatch}="$self->{HERE}->[$start+$_]->{type} (".
      ($start+$_).") doesn't match type $type";
    # the type of the $_th item doesn't match, sorry ...
    return 0 if $self->{HERE}->[$start+$_]->{type} ne $type;

    if (defined $re) {
#      print STDERR "RE=$re\n";
      $self->{mismatch}="$self->{HERE}->[$start+$_]->{type} : '"
	.$self->{HERE}->[$start+$_]->{content}."' doesn't match RE $re";

      return 0 if !($self->{HERE}->[$start+$_]->{content}=~/$re/);
      $self->{HERE}->[$start+$_]->{content}=~s/$re/$1/;
      $self->{HERE}->[$start+$_]->{type}='----' if !$1;
    } elsif (defined $val) {
       $self->{mismatch}="$self->{HERE}->[$start+$_]->{type} '"
	.$self->{HERE}->[$start+$_]->{content}."' doesn't match content '$val'";
      return 0 if ($self->{HERE}->[$start+$_]->{content} ne $val);
    }

    # okay. the whole expression match, let's record the value.
    $self->{"_$_"}=$self->{HERE}->[$start+$_];
  }
  foreach (0 ... $#pat) {
    push @content,$self->{"_$_"};
  }
  $self->{mismatch}="";
  return \@content;
}

# scans the code forward from THIS until we find a pattern 
# that matches the given one.
sub scan {
  my $self=shift;
  my @pat=@_;
  my $found;

  my ($type)=split /:/,$pat[0];
  for ($found=''; !$found && $self->{THIS}<=$#{$self->{HERE}}; 
       $self->{THIS}++) {
    $self->{HERE}->[$self->{THIS}]->{type} eq $type or next;
    $found = $self->match(0,@pat);
  }
  return $found;
}

sub clear {
  my $self=shift;
  my $i=0;
  foreach (@{$self->{HERE}}) {
#    print STDERR "<clear $_->{type}:$_->{content}>";
    $_->{content}='';
    $_->{type}='----';
    $i++;
  }
}


# returns the content of the Nth item from a match.
sub content {
  my $self=shift;
  my $n=shift;
  my $i=$n;
  my @val=@_;

  foreach (@val) {
    $self->{"_$i"}->{content}=$_;
    $self->{"_$i"}->{type}=$_?'TRAN':'----';
    $i++;
  }
  return &main::makeflat($self->{"_$n"}->{content})
    if ($self)->{"_$n"}->{type} eq 'LIST';
  return $self->{"_$n"}->{content};
}

sub rawcontent {
  my $self=shift;
  my $n = shift;

  return $self->{"_$n"};
}

sub lcontent {
  my $self=shift;
  my $n = shift;

  die "lcontent on non-list item".$self->show
    if $self->{"_$n"}->{type} ne 'LIST';
  return $self->{"_$n"}->{content};
}
