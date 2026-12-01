#pragma once
#include <QtCore>
#include <QHostAddress>
#include <stdexcept>
struct Image {QString role,version;QByteArray data,sha;};
inline QMap<QString,Image> loadPackage(const QString& manifest){
 QFile file(manifest);
 if(!file.open(QIODevice::ReadOnly)||file.size()>65536)throw std::runtime_error("Cannot read manifest");
 QJsonParseError error;auto doc=QJsonDocument::fromJson(file.readAll(),&error);
 if(error.error!=QJsonParseError::NoError||!doc.isObject())throw std::runtime_error("Invalid manifest JSON");
 auto obj=doc.object();
 if(obj["product"].toString()!="HV RH"||!obj["images"].isObject())throw std::runtime_error("Wrong firmware package");
 QDir root=QFileInfo(manifest).absoluteDir();QString prefix=root.canonicalPath();if(!prefix.endsWith('/'))prefix+='/';
 QMap<QString,Image> images;auto entries=obj["images"].toObject();
 if(entries.isEmpty())throw std::runtime_error("Empty firmware package");
 for(auto it=entries.begin();it!=entries.end();++it){
  QString role=it.key();auto item=it.value().toObject();
  if(role!="CTRL"&&role!="RH")throw std::runtime_error("Only CTRL/RH OTA supported");
  QString relative=item["file"].toString();
  if(relative.isEmpty()||QDir::isAbsolutePath(relative))throw std::runtime_error("Invalid firmware path");
  QFileInfo path(root.filePath(relative));
  if(!path.isFile()||!path.canonicalFilePath().startsWith(prefix,Qt::CaseSensitive))throw std::runtime_error("Image outside package");
  QFile bin(path.canonicalFilePath());
  if(!bin.open(QIODevice::ReadOnly)||bin.size()<256||bin.size()>0x140000)throw std::runtime_error("Invalid image size");
  Image image{role,item["version"].toString(),bin.readAll(),item["sha256"].toString().toLatin1().toLower()};
  QByteArray marker="HVRH_ROLE="+role.toLatin1()+";BOARD=EDGEBOX-ESP100;";
  if(item["board"].toString()!="EDGEBOX-ESP100"||!QRegularExpression("^HV RH v[0-9]{2}\\.[0-9]{2}\\.[0-9]{2}\\.[0-9]{2,}$").match(image.version).hasMatch()||!image.data.contains(image.version.toUtf8())||
    uchar(image.data[0])!=0xe9||!image.data.contains(marker)||
    QCryptographicHash::hash(image.data,QCryptographicHash::Sha256).toHex()!=image.sha)
    throw std::runtime_error("Image identity/checksum mismatch");
  images.insert(role,image);
 }
 return images;
}
inline bool validHost(const QString& host){QHostAddress a;return a.setAddress(host)&&a.protocol()==QAbstractSocket::IPv4Protocol&&a.toIPv4Address()>=0x01000000u&&a.toIPv4Address()<0xe0000000u&&!a.isMulticast()&&!a.isNull()&&a!=QHostAddress(QHostAddress::Broadcast);}

enum class StatusDecision { Invalid, Current, Available, Inhibited, Unpaired, Upload };
inline StatusDecision statusDecision(const QJsonObject& info,const QString& role,const QString& version,bool automatic,bool paired){
 if(info["product"].toString()!="HV RH"||info["role"].toString()!=role||info["board"].toString()!="EDGEBOX-ESP100"||info["version"].toString().isEmpty())return StatusDecision::Invalid;
 if(info["version"].toString()==version)return StatusDecision::Current;
 if(!automatic)return StatusDecision::Available;
 if(!info["idle"].isBool()||!info["idle"].toBool()||!info["motion_locked"].isBool()||!info["motion_locked"].toBool())return StatusDecision::Inhibited;
 if(!info["ota_ready"].isBool()||!info["ota_ready"].toBool()||!paired)return StatusDecision::Unpaired;
 return StatusDecision::Upload;
}
