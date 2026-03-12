mkdir a
echo hello > a/b # 创建文件 a/b，内容是 hello
mkdir c
echo hello > c/b
echo hello > b
find . b | xargs grep hello
