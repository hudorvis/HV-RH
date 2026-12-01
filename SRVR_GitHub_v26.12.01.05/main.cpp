#include <memory>
#include <QtWidgets>
#include <QtNetwork>
#include "package.h"
#include "Version.h"
class Window : public QWidget {
 QNetworkAccessManager net;QTimer timer;QElapsedTimer clock;
 QMap<QString,Image> images;QMap<QString,QLineEdit*> hosts;
 QMap<QString,bool> busy;QMap<QString,qint64> retry;
 QMap<QString,QString> statuses;QSet<QNetworkReply*> replies;
 QPlainTextEdit* log;QLineEdit* key;QCheckBox* automatic;QPushButton* start;QPushButton* choose;
 QString manifest;bool running=false;int generation=0;
 void event(const QString& role,const QString& text){
  if(statuses.value(role)==text)return;statuses[role]=text;
  log->appendPlainText(QTime::currentTime().toString("HH:mm:ss")+"  "+role+": "+text);
 }
 QNetworkRequest request(const QString& host,const QString& path,int timeout){
  QNetworkRequest r(QUrl("http://"+host+path));r.setTransferTimeout(timeout);
  r.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);return r;
 }
 void track(QNetworkReply* r,int timeout){
  r->setReadBufferSize(4097);
  connect(r,&QNetworkReply::readyRead,this,[r](){if(r->bytesAvailable()>4096)r->abort();});
  replies.insert(r);QTimer::singleShot(timeout,r,[r](){if(!r->isFinished())r->abort();});
 }
 void upload(const QString& role,const QString& host){
  Image image=images.value(role);int token=generation;
  auto req=request(host,"/api/update",30000);
  req.setRawHeader("X-HVRH-Key",key->text().toUtf8());
  req.setRawHeader("X-HVRH-Role",role.toLatin1());req.setRawHeader("X-HVRH-SHA256",image.sha);
  req.setRawHeader("X-HVRH-Size",QByteArray::number(image.data.size()));
  auto multi=new QHttpMultiPart(QHttpMultiPart::FormDataType);
  QHttpPart part;part.setHeader(QNetworkRequest::ContentTypeHeader,"application/octet-stream");
  part.setHeader(QNetworkRequest::ContentDispositionHeader,"form-data; name=\"firmware\"; filename=\""+role+".bin\"");
  part.setBody(image.data);multi->append(part);
  busy[role]=true;retry[role]=clock.elapsed()+30000;
  auto reply=net.post(req,multi);multi->setParent(reply);track(reply,30000);
  event(role,"Uploading verified firmware");auto percent=std::make_shared<int>(-1);
  connect(reply,&QNetworkReply::uploadProgress,this,[this,role,percent,token](qint64 sent,qint64 total){
   if(token!=generation||total<=0)return;int p=int(sent*100/total)/10*10;
   if(p>*percent){*percent=p;event(role,QString("Firmware upload %1%").arg(p));}
  });
  connect(reply,&QNetworkReply::finished,this,[this,reply,role,token](){
   replies.remove(reply);reply->deleteLater();if(token!=generation)return;busy[role]=false;
   if(reply->error()!=QNetworkReply::NoError||reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200)
    event(role,"Update failed or rejected; retry in 30 seconds");
   else event(role,"Upload accepted; waiting for reboot/version verification");
  });
 }
 void poll(const QString& role){
  if(!running||busy.value(role))return;QString host=hosts[role]->text().trimmed();
  busy[role]=true;int token=generation;auto reply=net.get(request(host,"/api/info",2000));track(reply,2500);
  connect(reply,&QNetworkReply::finished,this,[this,reply,role,host,token](){
   replies.remove(reply);reply->deleteLater();if(token!=generation)return;busy[role]=false;
   if(reply->error()!=QNetworkReply::NoError||reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200||reply->bytesAvailable()>4096){event(role,"Offline / invalid status response");return;}
   QJsonParseError parse;auto doc=QJsonDocument::fromJson(reply->readAll(),&parse);auto info=doc.object();
   auto decision=parse.error==QJsonParseError::NoError?statusDecision(info,role,images[role].version,automatic->isChecked(),key->text().toUtf8().size()>=24):StatusDecision::Invalid;
   switch(decision){
    case StatusDecision::Invalid:event(role,"Device identity/status mismatch");return;
    case StatusDecision::Current:event(role,"Online - "+images[role].version);return;
    case StatusDecision::Available:event(role,"Online - update available");return;
    case StatusDecision::Inhibited:event(role,"Update waiting - outputs not inhibited");return;
    case StatusDecision::Unpaired:event(role,"Update waiting - pairing not provisioned");return;
    case StatusDecision::Upload:break;
   }
   if(clock.elapsed()<retry.value(role))return;
   upload(role,host);
  });
 }
 void setRunning(bool on){
  if(on){
   if(images.isEmpty()){QMessageBox::information(this,"Firmware package","Choose firmware_set.json first.");return;}
   for(auto it=hosts.begin();it!=hosts.end();++it)if(!validHost(it.value()->text().trimmed())){QMessageBox::warning(this,"Address","Enter numeric IPv4 node addresses.");return;}
   if(hosts["CTRL"]->text().trimmed()==hosts["RH"]->text().trimmed()){QMessageBox::warning(this,"Address","CTRL and RH need separate addresses.");return;}
  }
  running=on;++generation;auto pending=replies;for(auto r:pending)r->abort();busy.clear();
  choose->setEnabled(!on);key->setEnabled(!on);automatic->setEnabled(!on);
  for(auto edit:hosts)edit->setEnabled(!on);
  start->setText(on?"Stop updater":"Start updater");
  if(on){timer.start(3000);for(auto role:images.keys())poll(role);}else timer.stop();
 }
public:
 bool bundledValid()const{return images.contains("CTRL")&&images.contains("RH");}
 Window(){
  clock.start();net.setProxy(QNetworkProxy::NoProxy);setWindowTitle(QString("HV RH SRVR v")+HV_RH_REVISION);resize(760,560);
  auto layout=new QVBoxLayout(this);auto title=new QLabel("HV RH  |  SRVR");title->setStyleSheet("color:#26d5ff;font-size:22px");layout->addWidget(title);
  layout->addWidget(new QLabel("Firmware updates only - nodes operate independently of SRVR"));
  auto form=new QFormLayout;for(auto role:{"CTRL","RH"}){auto e=new QLineEdit(QString(role)=="CTRL"?"172.20.1.101":"172.20.1.102");hosts[role]=e;form->addRow(role,e);}
  key=new QLineEdit(qEnvironmentVariable("HV_RH_UPDATE_KEY"));key->setEchoMode(QLineEdit::Password);form->addRow("Pairing key (session only)",key);layout->addLayout(form);
  choose=new QPushButton("Choose firmware_set.json");layout->addWidget(choose);
  connect(choose,&QPushButton::clicked,this,[this](){
   auto path=QFileDialog::getOpenFileName(this,"Choose firmware package",QString(),"Firmware manifest (firmware_set.json)");
   if(path.isEmpty())return;
   try{auto candidate=loadPackage(path);images=candidate;manifest=path;choose->setText(QFileInfo(path).fileName()+" - "+images.first().version);retry.clear();statuses.clear();event("Package","SHA256 and board/role checks passed");}
   catch(const std::exception& e){QMessageBox::warning(this,"Invalid package",e.what());}
  });
  automatic=new QCheckBox("Automatically install the selected package when versions differ");automatic->setChecked(true);layout->addWidget(automatic);
  layout->addWidget(new QLabel("CTRL-TS: RS485 update relay pending. Public unpaired firmware cannot accept OTA."));
  start=new QPushButton("Start updater");layout->addWidget(start);connect(start,&QPushButton::clicked,this,[this](){setRunning(!running);});
  log=new QPlainTextEdit;log->setReadOnly(true);log->setMaximumBlockCount(500);layout->addWidget(log);
  QString bundled=QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
  bundled+="/../Resources";
#endif
  bundled+="/firmware_bundle/firmware_set.json";
  if(QFileInfo::exists(bundled)){try{images=loadPackage(bundled);manifest=bundled;choose->setText("Bundled firmware - "+images.first().version);event("Package","Matching bundled firmware validated");}catch(...){event("Package","Bundled firmware invalid; choose a valid manifest");}}
  connect(&timer,&QTimer::timeout,this,[this](){for(auto role:images.keys())poll(role);});
  setStyleSheet("QWidget{background:#0f1316;color:#aeb4b1;font-size:13px;}QLineEdit,QPlainTextEdit{background:#171c20;border:1px solid #4a4f52;padding:7px;}QPushButton{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #293136,stop:1 #171c20);border:1px solid #4a4f52;padding:9px;border-radius:5px;}QPushButton:disabled{color:#555;}");
 }
 ~Window(){++generation;auto pending=replies;for(auto r:pending){r->disconnect(this);r->abort();}}
};
int main(int argc,char** argv){QApplication app(argc,argv);app.setApplicationName("HV RH SRVR");app.setApplicationVersion(HV_RH_REVISION);Window w;if(app.arguments().contains("--smoke-test")){if(!w.bundledValid()){qCritical("Bundled firmware failed validation");return 2;}QTimer::singleShot(300,&app,&QCoreApplication::quit);}else w.show();return app.exec();}
