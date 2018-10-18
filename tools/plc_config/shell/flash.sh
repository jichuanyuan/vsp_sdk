#!/bin/bash




> ctrl_bin
for ((i=0; i > -1; i++))
do
#    echo $i
str="(?<=\"index\":"${i}",\"event\":)[0-9]+"
#echo grep -Po ${str} ctrl_config
ret0=$(grep -Po ${str} ctrl_config)
#echo ret0 ${ret0}
#变量不得大于255
if [ ! $ret0 ];then
    break 2
fi
#变量不得大于255
if [ 255 -lt ${ret0} ];then
    break 2
fi
#以16进制追加入文件 ctrl_bin
ret0=$((8#${ret0}))
#确保下一步的输入为两位数
if [ $(expr ${#ret2} - 2) ];then
ret2="0"${ret2} 
fi
echo $ret0 | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin

ret0=$(grep -Po ${str} ctrl_config)
str="(?<=\"index\":"${i}",\"event\":"${ret0}",\"led\":)[0-9]+"
ret1=$(grep -Po ${str} ctrl_config)
#变量不得大于255
if [ 255 -lt ${ret1} ];then
    break 2
fi
ret1="0"$((8#${ret1}))
#确保下一步的输入为两位数
if [ $(expr ${#ret1} - 2) ];then
ret2="0"${ret1}
fi
#以16进制追加入文件 ctrl_bin
echo ret1 ${ret1}
echo $ret1 | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin

ret1=$(grep -Po ${str} ctrl_config)
str="(?<=\"index\":"${i}",\"event\":"${ret0}",\"led\":"${ret1}",\"wav\":)[0-9]+"
ret2=$(grep -Po ${str} ctrl_config)
#变量不得大于255
if [ 255 -lt ${ret2} ];then
    break 2
fi
ret2=$((8#${ret2}))
#确保下一步的输入为两位数
if [ $(expr ${#ret2} - 2) ];then
ret2="0"${ret2} 
fi
echo ret2 ${ret2}
#以16进制追加入文件 ctrl_bin
echo $ret2 | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin
ret2=$(grep -Po ${str} ctrl_config)



echo
echo
echo ctrl_bin :

hexdump -C ctrl_bin
echo
done
filename=ctrl_bin
filesize=`ls -l $filename | awk '{ print $5 }'`
maxsize=$((29))

if [ $filesize -gt $maxsize ];then  
    echo "head = $filesize > $maxsize"  
    echo "error"  
else
    while [ $filesize -le $maxsize ];do
        echo  $filesize
        ret="00"
        echo $ret | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin
        filesize=`ls -l $filename | awk '{ print $5 }'`
    done
fi

cat open.wav >> ctrl_bin

filename=ctrl_bin
filesize=`ls -l $filename | awk '{ print $5 }'`
maxsize=$((30029))

if [ $filesize -gt $maxsize ];then  
    echo "head = $filesize > $maxsize"  
    echo "error"  
else
    while [ $filesize -le $maxsize ];do
        echo  $filesize
        ret="00"
        echo $ret | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin
        filesize=`ls -l $filename | awk '{ print $5 }'`
    done
fi

cat close.wav >> ctrl_bin

filename=ctrl_bin
filesize=`ls -l $filename | awk '{ print $5 }'`
maxsize=$((60029))

if [ $filesize -gt $maxsize ];then  
    echo "head = $filesize > $maxsize"  
    echo "error"  
else
    while [ $filesize -le $maxsize ];do
        echo  $filesize
        ret="00"
        echo $ret | sed 's/\(..\)/\\\\x\1/g' | xargs echo -ne >> ctrl_bin
        filesize=`ls -l $filename | awk '{ print $5 }'`
    done
fi

hexdump -C ctrl_bin
ls -l ctrl_bin


