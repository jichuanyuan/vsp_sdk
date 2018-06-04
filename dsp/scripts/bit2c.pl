#!/usr/bin/perl
$THIS   = "bit2c.pl";
$now    = `date +%Y%m%d-%H%M%S`; chomp ($now);

$HELP_MESSAGE   = "
BIT ASM HEADER Generator version 2.0
usage : $THIS [-w#] <infile(.out extension)> <outfile(.h extension)>
";

$option{MAX_ERROR}  = 10;
$option{VERBOSE}    = 1;

############################################################
#   argument parsing
############################################################
unless (@ARGV) { help (); }

for (my $i=0; $i<@ARGV; $i=$i+1) {
    my $arg = $ARGV[$i];
    if ($arg =~ m/^-/) {
        if (($arg eq m/-verbose/) || ($arg eq m/-v/)) {
            $option{VERBOSE}    = 1;
        } elsif (($arg eq m/-debug/) || ($arg eq m/-d/)) {
            $option{DEBUG}    = 1;
        } elsif (($arg eq m/-quite/) || ($arg eq m/-q/)) {
            $option{VERBOSE}    = 0;

        ########################################
        } elsif ($arg =~ m/-w/) {
            $arg    =~ s/-w//;
            $option{CODE_SIZE}   = $arg;

        ########################################
        } elsif ($arg =~ m/-h/) {
            message ("HELP");
        } else {
            message ("ERROR", "undefined option '$arg'");
        }
    } else {
        if (!defined $option{OUT_FILENAME}) { 
            $option{OUT_FILENAME}   = $arg;
        } elsif (!defined $option{H_FILENAME}) {
            $option{H_FILENAME}     = $arg;
        } elsif (!defined $option{B_FILENAME}) {
            $option{B_FILENAME}     = $arg;
        } else {
            message ("ERROR", "undefined additional argument '$arg'");
        }
    }
}

if (!defined ($option{H_FILENAME})) { 
    $option{H_FILENAME} = $option{OUT_FILENAME};
    $option{H_FILENAME} =~ s/\.out/\.h/;
}


if (!defined ($option{B_FILENAME})) { 
    $option{B_FILENAME} = $option{OUT_FILENAME};
    $option{B_FILENAME} =~ s/\.out/\_code/;
}


############################################################
#   start of main
############################################################

@out    = file_read ($option{OUT_FILENAME});

#readline @out;



if (defined ($option{CODE_SIZE}) && (@out > $option{CODE_SIZE})) {
    message ("ERROR", "$option{OUT_FILENAME} has more than max code size ($option{CODE_SIZE}");
}

$h  = "";
$h = add_line ($h, "////////////////////////////////////////////");
$h = add_line ($h, "// BIT ASSEMBLY CODE TABLE                  ");
$h = add_line ($h, "//    generated with <$option{OUT_FILENAME}>");
$h = add_line ($h, "//    generated at $now                     ");
$h = add_line ($h, "////////////////////////////////////////////");

$h = add_line ($h, "const long long  $option{B_FILENAME} [$option{CODE_SIZE}] = {");



my $line;
my $i=0;
for ($i=0; $i<@out; $i=$i+1) {
    chomp ($out[$i]);

    #$line   = $line."0x$out[$i], ";
     #$h = add_line ($h, $line);

     $j  = op_mod ($i, 1);

     if ($j == 0) {
         $line   = "";
     }

     $line   = $line."0x$out[$i], ";

     if ($j == 0) {
         $h = add_line ($h, $line);
     }
}

$h = add_line ($h, "};");

file_write_oneline ($option{H_FILENAME}, $h);

exit (0);

############################################################
#   sub routine
############################################################
sub op_mod {
    my $i   = shift;
    my $d   = shift;
    my $m;

    $m  = $i - int ($i/$d) * $d;

#    print ("debug: i=$i, d=$d, m=$m\n");
    return $m;
}

sub add_line {
    my $h       = shift;
    my $line    = shift;
    $h  = $h.$line."\n";
    return $h;
}

############################################################
#   default sub routine
############################################################
sub file_read {
    my $filename    = shift;
    my @line;

    if (open (FILE, $filename)) {

        #readline FILE;
        #if(@line = ~ m/@/)
        #   push (@line, $_);




        if ($option{VERBOSE}) { message ("NOTE", "reading from '$filename'"); }

        while (<FILE>) {
            $a = $_;
            if($_ =  m/@/)
            {
                message ("skip @ '$filename'");
            }
            else
            {

                push (@line, $a);
            }
        }
        close (FILE);
    } else {
        message ("FATAL", "cannot read from '$filename'");
    }

    return @line;
}

sub file_write {
    my $filename    = shift;
    my $line_ref    = shift;
    my @line    = @$line_ref;

    if (open (FILE, "> $filename")) {

        if ($option{VERBOSE}) { message ("NOTE", "writing to '$filename'"); }

        foreach $line (@line) {
            print FILE $line;
        }
        close (FILE);
    } else {
        message ("ERROR", "cannot write to '$filename'");
    }
}

sub file_write_oneline {
    my $filename    = shift;
    my $line        = shift;

    if (open (FILE, "> $filename")) {

        if ($option{VERBOSE}) { message ("NOTE", "writing to '$filename'"); }

        print FILE $line;
        close (FILE);
    } else {
        message ("ERROR", "cannot write to '$filename'");
    }
}

############################################################
#   help message
############################################################
sub message {
    my $type    = shift;
    my $message = shift;

    print $type.":".$message."\n";

    if ($type =~ m/error/i) {
        $option{n_error}    = $option{n_error} + 1;

        if ($option{n_error} >= $option{MAX_ERROR}) {
            print "FATAL: number of errors ($option{n_error}) exceeds the maximum ($option{MAX_ERROR}\n";
            exit (0);
        }
    } elsif ($type =~ m/warning/i) {
        $option{n_warning} = $option{n_warning} + 1;
    } elsif ($type =~ m/note/i) {
        $option{n_note}    = $option{n_note} + 1;
    } elsif ($type =~ m/fatal/i) {
        exit (0);
    } else {
        $option{"n_$type"}  = $option{"n_$type"} + 1;
    }
}

sub help {
    print $HELP_MESSAGE."\n";
    exit (0);
}
