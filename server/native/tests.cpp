#include "package.h"
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);QTemporaryDir temp;auto root=temp.path();QFile bin(root+"/CTRL.bin");
 QByteArray data(300,'x');data[0]=char(0xe9);data.replace(1,36,"HVRH_ROLE=CTRL;BOARD=EDGEBOX-ESP100;");
 bin.open(QIODevice::WriteOnly);bin.write(data);bin.close();
 QJsonObject image{{"file","CTRL.bin"},{"board","EDGEBOX-ESP100"},{"version","test"},{"sha256",QString(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex())}};
 auto write=[&](QJsonObject i){QFile f(root+"/firmware_set.json");f.open(QIODevice::WriteOnly);f.write(QJsonDocument(QJsonObject{{"product","HV RH"},{"images",QJsonObject{{"CTRL",i}}}}).toJson());};
 auto rejects=[&](){try{loadPackage(root+"/firmware_set.json");return false;}catch(...){return true;}};
 write(image);if(loadPackage(root+"/firmware_set.json").size()!=1)return 1;
 auto altered=image;altered["sha256"]="bad";write(altered);if(!rejects())return 2;
 altered=image;altered["file"]="../outside.bin";write(altered);if(!rejects())return 3;
 altered=image;altered["board"]="WRONG";write(altered);if(!rejects())return 4;
 altered=image;altered["file"]=root+"/CTRL.bin";write(altered);if(!rejects())return 5;
 if(!validHost("172.20.1.101")||validHost("host.example")||validHost("::1")||validHost("224.0.0.1"))return 6;
 qInfo("PASS package checksum, identity, traversal, absolute paths and IPv4 validation");return 0;
}
