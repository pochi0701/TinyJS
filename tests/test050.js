// test050: directory listings omit dot entries
var entries = scandir("tests");
result = (entries.indexOf("tests/.") < 0) && (entries.indexOf("tests/..") < 0);
