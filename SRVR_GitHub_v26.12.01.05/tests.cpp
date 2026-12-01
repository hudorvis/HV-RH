#include "package.h"
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);QTemporaryDir temp;auto root=temp.path();QFile bin(root+"/CTRL.bin");
 QByteArray data(300,'x');data[0]=char(0xe9);data.replace(1,36,"HVRH_ROLE=CTRL;BOARD=EDGEBOX-ESP100;");data.append("HV RH v26.12.01.05");
 bin.open(QIODevice::WriteOnly);bin.write(data);bin.close();
 QJsonObject image{{"file","CTRL.bin"},{"board","EDGEBOX-ESP100"},{"version","HV RH v26.12.01.05"},{"sha256",QString(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex())}};
 auto write=[&](QJsonObject i){QFile f(root+"/firmware_set.json");f.open(QIODevice::WriteOnly);f.write(QJsonDocument(QJsonObject{{"product","HV RH"},{"images",QJsonObject{{"CTRL",i}}}}).toJson());};
 auto rejects=[&](){try{loadPackage(root+"/firmware_set.json");return false;}catch(...){return true;}};
 write(image);if(loadPackage(root+"/firmware_set.json").size()!=1)return 1;
 auto altered=image;altered["sha256"]="bad";write(altered);if(!rejects())return 2;
 altered=image;altered["file"]="../outside.bin";write(altered);if(!rejects())return 3;
 altered=image;altered["board"]="WRONG";write(altered);if(!rejects())return 4;
 altered=image;altered["file"]=root+"/CTRL.bin";write(altered);if(!rejects())return 5;
 if(!validHost("172.20.1.101")||validHost("host.example")||validHost("::1")||validHost("224.0.0.1"))return 6;
 altered=image;altered["version"]="HV RH v26.12.01.06";write(altered);if(!rejects())return 7;
 if(validHost("0.1.2.3")||validHost("240.1.2.3"))return 8;
 QJsonObject status{{"product","HV RH"},{"role","CTRL"},{"board","EDGEBOX-ESP100"},{"version","old"},{"idle",true},{"motion_locked",true},{"ota_ready",true}};
 if(statusDecision(status,"CTRL","new",true,true)!=StatusDecision::Upload)return 9;
 if(statusDecision(status,"CTRL","new",false,true)!=StatusDecision::Available)return 10;
 if(statusDecision(status,"CTRL","new",true,false)!=StatusDecision::Unpaired)return 11;
 if(statusDecision(status,"RH","new",true,true)!=StatusDecision::Invalid)return 12;
 auto bad=status;bad["idle"]="true";if(statusDecision(bad,"CTRL","new",true,true)!=StatusDecision::Inhibited)return 13;
 bad=status;bad["motion_locked"]=false;if(statusDecision(bad,"CTRL","new",true,true)!=StatusDecision::Inhibited)return 14;
 bad=status;bad["version"]="";if(statusDecision(bad,"CTRL","new",true,true)!=StatusDecision::Invalid)return 15;
 if(statusDecision(status,"CTRL","old",true,true)!=StatusDecision::Current)return 16;
 qInfo("PASS package checksum, identity, traversal, absolute paths and IPv4 validation");return 0;
}
