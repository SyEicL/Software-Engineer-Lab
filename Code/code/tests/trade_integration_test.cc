#include <cstdio>
#include <iostream>
#include <string>

#include "market/service.h"

namespace {
struct TestDatabase {
  std::string path = "trade-" + market::RandomToken() + ".db";
  std::string lock = path + ".lock";

  ~TestDatabase() {
    std::remove(path.c_str());
    std::remove(lock.c_str());
  }
};

class TradeChecks {
 public:
  void Check(bool passed, const char* description) {
    failures += !passed;
    std::cout << (passed ? "PASS " : "FAIL ") << description << '\n';
  }

  int failures = 0;
};

void Trade(TradeChecks& checks) {
  using namespace market;
  TestDatabase database;
  Pbkdf2Hasher hasher;
  Id product = 0, reservation = 0, order = 0, seller_id = 0;
  std::string old_session;
  {
    FileRepository repository(database.path);
    Marketplace app(repository, hasher);
    app.BootstrapAdmin("13900000001", "Admin1234");
    seller_id = app.Register("13900000002", "Seller1234", "Seller");
    app.Register("13900000003", "Buyer1234", "Buyer");
    const auto admin = app.Login("13900000001", "Admin1234");
    const auto seller = app.Login("13900000002", "Seller1234");
    const auto buyer = app.Login("13900000003", "Buyer1234");
    old_session = buyer;
    checks.Check(app.Me(seller).seller == SellerStatus::kNone,
                 "I01 registration and login establish the initial role");
    app.ApplySeller(seller);
    app.ReviewSeller(admin, seller_id, true);
    checks.Check(app.Me(seller).seller == SellerStatus::kApproved,
                 "I02 approved role enables seller operations");
    product = app.PublishDraft(seller, "Reference book", "Books", 2899,
                               "Used copy");
    app.SubmitProduct(seller, product);
    app.ReviewProduct(admin, product, true);
    const auto listing = app.SearchProducts({}).at(0);
    checks.Check(listing.id == product && listing.price == 2899,
                 "I03 approved product is publicly listed at 2899 cents");
    app.AddToCart(buyer, product);
    checks.Check(app.Cart(buyer).at(0).id == product,
                 "I04 cart refers to the published product");
    reservation = app.Reserve(buyer, product, listing.version, "trade-reserve");
    checks.Check(app.Cart(buyer).empty() &&
                     app.MyProducts(seller).at(0).hold_id == reservation &&
                     app.Reserve(buyer, product, listing.version,
                                 "trade-reserve") == reservation,
                 "I05 reservation consumes cart entry and retry reuses hold");
    app.Confirm(seller, reservation, app.Reservations(seller).at(0).version);
    order = app.CreateOrder(buyer, reservation, "Campus pickup");
    app.Pay(buyer, order, "trade-pay");
    app.Pay(buyer, order, "trade-pay");
    const auto paid = app.Orders(buyer);
    checks.Check(paid.size() == 1 && paid.at(0).status == OrderStatus::kPaid &&
                     paid.at(0).amount == 2899,
                 "I06 order snapshots price and payment retry keeps one order");
    app.Ship(seller, order, "TRACK-001");
    app.Receive(buyer, order);
    const auto stats = app.Stats(seller);
    checks.Check(stats.completed_orders == 1 && stats.completed_amount == 2899 &&
                     app.SearchProducts({}).empty(),
                 "I07 delivery closes the listing and updates seller totals");

    const auto cancelled_product =
        app.PublishDraft(seller, "Second book", "Books", 510, "Used copy");
    app.SubmitProduct(seller, cancelled_product);
    app.ReviewProduct(admin, cancelled_product, true);
    const auto second = app.SearchProducts({}).at(0);
    const auto second_reservation =
        app.Reserve(buyer, second.id, second.version, "cancel-reserve");
    app.Confirm(seller, second_reservation,
                app.Reservations(seller).at(1).version);
    app.CancelOrder(buyer,
                    app.CreateOrder(buyer, second_reservation, "Campus"));
    app.Freeze(admin, seller_id, true);
    const auto frozen = app.Orders(buyer);
    checks.Check(frozen.at(0).settlement_held &&
                     frozen.at(1).status == OrderStatus::kClosed &&
                     !frozen.at(1).settlement_held,
                 "I08 freeze holds completed proceeds only when funds exist");
    app.Freeze(admin, seller_id, false);
    app.DeleteProduct(seller, cancelled_product);
    const auto deleted_version = app.MyProducts(seller).at(1).version;
    bool rejected = false;
    try {
      app.DeleteProduct(seller, cancelled_product);
    } catch (const Error& error) {
      if (error.code() != ErrorCode::kConflict) throw;
      rejected = true;
    }
    checks.Check(rejected &&
                     app.MyProducts(seller).at(1).version == deleted_version,
                 "I09 repeated deletion preserves the deleted record version");
  }
  {
    FileRepository repository(database.path);
    Marketplace app(repository, hasher);
    const auto buyer = app.Login("13900000003", "Buyer1234");
    const auto seller = app.Login("13900000002", "Seller1234");
    const auto admin = app.Login("13900000001", "Admin1234");
    const auto restored = app.Orders(buyer).at(0);
    const auto audits = app.Audits(admin);
    bool received_audit = false;
    for (const auto& entry : audits) {
      if (entry.action == "receive") received_audit = true;
    }
    bool expired = false;
    try {
      app.Me(old_session);
    } catch (const Error& error) {
      if (error.code() != ErrorCode::kUnauthenticated) throw;
      expired = true;
    }
    checks.Check(restored.id == order && restored.reservation_id == reservation &&
                     restored.product_id == product && restored.amount == 2899 &&
                     restored.status == OrderStatus::kCompleted &&
                     restored.tracking_number == "TRACK-001" &&
                     !restored.settlement_held &&
                     app.Reservations(buyer).at(0).status ==
                         ReservationStatus::kCompleted &&
                     app.MyProducts(seller).at(0).hold_id == reservation &&
                     app.Cart(buyer).empty() && received_audit && expired,
                 "I10 restart restores related records and audit, expires session");
  }
}
}  // namespace

int main() {
  try {
    TradeChecks checks;
    Trade(checks);
    return checks.failures == 0 ? 0 : 1;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
