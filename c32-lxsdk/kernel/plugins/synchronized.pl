# this plug-in adds a facility for writing synchronizing code. 
#
# synchronizer <C declaration>
#   defines the declared object as a synchronizer. Makes synchronization
#   plugin know its type. 
#
# synchronized(<synchronizer>, <more synchronizers>) { ... }
#   issues the enclosed code between synchronizer.wait() and synchronizer.signal()

# NOTE: it's unlikely in 'normal' code that synchronizers will be held by 
#   direct variables and are more likely to be bound to other structures 
#   (much like a kOwnedSem for the pgSpace structure)



my %sync_init=();  # remembers how synchronizer of type X has to be created
my %sync_lock=();  # remembers how synchronizer is locked
my %sync_unlock=();# same for unlocking.

if (exists $options{knowledge}) {
  foreach (@{$options{knowledge}->{synchronizers}}) {
    my ($i,$l,$u) = split /:/,$options{knowledge}->{"sync_$_"};
    $sync_init{$_}=$i;
    $sync_lock{$_}=$l;
    $sync_unlock{$_}=$u;
  }
}

sub synchronized_hook {
  my ($tagname, $mode)=@_;
  my $code=new Tokens::Filter @_[2,3];

  
