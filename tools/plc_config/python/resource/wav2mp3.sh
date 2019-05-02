#!/bin/bash


version="v1_0"
wav_floder=" "
mp3_floder=" "
mp3_rate="16000"
mp3_bitrate="64000"

while  getopts  "vhs:o:r:b: "  arg #选项后面的冒号表示该选项需要参数
do
    case  $arg  in
        v)
            echo  "$0 version: $version" #参数存在$OPTARG中
            exit 0
            ;;
        h)
            echo  "Usage: ./wav2mp3.sh [-s <source wav path>] [-o <out_path>] [-r <rate> (default: 16000)] [-b <bitrate> (default: 64000)] [-h (call help)]"
            exit 0
            ;;
        s)
            wav_floder=$OPTARG
            ;;
        o)
            mp3_floder=$OPTARG
            ;;
        r)
            mp3_rate=$OPTARG
            ;;
        b)
            mp3_bitrate=$OPTARG
            ;;
        ?)  #当有不认识的选项的时候arg为 ?
            echo  "Argument error! Usage: ./wav2mp3.sh [-s <source wav path>] [-o <out_path>] [-r <rate> (default: 16000)] [-b <bitrate> (default: 64000)] [-h (call help)]"
            exit  -1
            ;;
    esac
done

if [ "$wav_floder" == " " ];then
    echo  "Argument error! Usage: ./wav2mp3.sh [-s <source wav path>] [-o <out_path>] [-r <rate> (default: 16000)] [-b <bitrate> (default: 64000)] [-h (call help)]"
    exit -1
fi

if [ "$mp3_floder" == " " ];then
    echo  "Argument error! Usage: ./wav2mp3.sh [-s <source wav path>] [-o <out_path>] [-r <rate> (default: 16000)] [-b <bitrate> (default: 64000)] [-h (call help)]"
    exit -1
fi

if [ ! -d "$wav_floder"/ ]; then
    echo  "Argument error! Usage: ./wav2mp3.sh [-s <source wav path>] [-o <out_path>] [-r <rate> (default: 16000)] [-b <bitrate> (default: 64000)] [-h (call help)]"
    exit -1
fi

if [ ! -d "$mp3_floder"/ ]; then
    mkdir "$mp3_floder"
fi

for wav in $wav_floder/*.wav
do
    full_name=$(basename "$wav");
    file_name=${full_name%.*};
    if test -f $wav ; then
        echo
        echo "ffmpeg -y -i $wav -vn -ar $mp3_rate -ac 1 -ab $mp3_bitrate -f mp3 ./$mp3_floder/$file_name.mp3"
        ffmpeg -y -i $wav -vn -ar $mp3_rate -ac 1 -ab $mp3_bitrate -f mp3 ./$mp3_floder/$file_name.mp3
    fi
done
