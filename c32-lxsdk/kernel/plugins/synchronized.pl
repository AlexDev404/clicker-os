# this plug-in adds a facility for writing synchronizing code. 
#
# note: yes, i'm hard-coding the available synchronizers types.
#
# synchronized(<synchronizer>, <more synchronizers>) { ... }
#   issues the enclosed code between synchronizer.wait() and synchronizer.signal()

# NOTE: it's unlikely in 'normal' code that synchronizers will be held by 
#   direct variables and are more likely to be bound to other structures 
#   (much like a kOwnedSem for the pgSpace structure)


%semantic=(
	   kMutex=>['kSysLock($$)','kSysUnlock($$)','dword __flags'],
	   kSemaphore=>['ksemWait($$)','ksemSignal($$)'],
	   kOwnedSem=>['kownWait($$)','kownSignal($$)'],
	  );

# "@synchronizer <semantic> <syncvar>"
# "@synchronizer <semantic> <syncvar> = (<expression>)
# example:
#  @synchronizer kSemaphore modsem;
#  @synchronizer kOwnedSem  pgsync = (pgCurrSpace()->space->lock);
sub synchornizer_hook {
  # store somewhere that "syncname" is a valid synchronizer associated with
  # the given semantic.

  # rewrite the code (or discard it)

  # make sure any attempt to get out of the block will first release the
  # synchronizer.
}


# NOTE: we need a clean way to make sure "return" based plugins will 
#  discover that they shouldn't do nasty things.
